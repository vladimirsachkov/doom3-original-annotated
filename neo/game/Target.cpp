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
[EN] File overview (Target.cpp): implementation of all target_* entities.
     Target entities are invisible logic helpers placed in maps: when
     activated (EV_Activate from a trigger/button or another target) they
     remove/show/damage/fade/recolor/retarget entities, issue session commands
     (map change/disconnect), change player FOV/influence/view, give items,
     PDA emails, security armor, change key/value spawnargs, lock doors, call
     entity script functions, toggle weapons/stamina, show hints and fade
     sound classes. These actions directly drive scripted map events, boss
     arena transitions, demonic "hell" sequences, pickups and player HUD.
     Existing overview comment translated below: invisible entities that
     affect other entities or the world when activated.
[RU] Обзор файла (Target.cpp): реализация всех сущностей target_*. Это
     невидимая логическая обвязка карт: при активации (EV_Activate от
     триггера/кнопки или другой цели) они удаляют/показывают/повреждают/
     затемняют/перекрашивают/перенацеливают сущности, отдают команды сессии
     (смена карты/отключение), меняют FOV/влияние/вид игрока, выдают предметы,
     письма КПК, броню, меняют spawnargs ключ/значение, запирают двери,
     вызывают скриптовые функции сущностей, переключают оружие/выносливость,
     показывают подсказки и приглушают классы звука. Эти действия напрямую
     управляют скриптовыми событиями карт, переходами арен, адскими
     последовательностями, подборами и HUD игрока.
     Перевод существующего комментария-обзора: невидимые сущности, влияющие
     на другие сущности или мир при активации.
=============================================================================
*/
/*

Invisible entities that affect other entities or the world when activated.

*/

// [EN] Engine precompiled header (types, containers, math, declarations). / [RU] Предкомпилированный заголовок движка (типы, контейнеры, математика, объявления).
#include "../idlib/precompiled.h"
// [EN] MSVC precompiled-header stop marker. / [RU] Маркер остановки предкомпилированного заголовка MSVC.
#pragma hdrstop

// [EN] Main game header: idTarget, idEntity, idPlayer, idLight, idSound, idDoor, events and gameLocal. / [RU] Главный заголовок игры: idTarget, idEntity, idPlayer, idLight, idSound, idDoor, события и gameLocal.
#include "Game_local.h"

/*
===============================================================================

idTarget

===============================================================================
*/

// [EN] Register idTarget class (base marker class for target_* entities; inherits target list from idEntity). / [RU] Регистрация класса idTarget (базовый класс-маркер для target_*; список целей наследует от idEntity).
CLASS_DECLARATION( idEntity, idTarget )
// [EN] End idTarget class declaration (no events/methods added). / [RU] Конец объявления класса idTarget (событий/методов не добавлено).
END_CLASS


/*
===============================================================================

idTarget_Remove

===============================================================================
*/

// [EN] Register idTarget_Remove class (removes target entities and itself). / [RU] Регистрация класса idTarget_Remove (удаляет цели и себя).
CLASS_DECLARATION( idTarget, idTarget_Remove )
	// [EN] Bind EV_Activate event to idTarget_Remove::Event_Activate handler. / [RU] Привязать событие EV_Activate к обработчику idTarget_Remove::Event_Activate.
	EVENT( EV_Activate, idTarget_Remove::Event_Activate )
// [EN] End idTarget_Remove class declaration. / [RU] Конец объявления класса idTarget_Remove.
END_CLASS

/*
================
idTarget_Remove::Event_Activate
================
*/
/*
================
[EN] idTarget_Remove::Event_Activate: removes every entity in this target's
     target list by posting delayed-by-0 EV_Remove to each valid target, then
     posts EV_Remove to itself so the target entity also disappears. Used in
     maps for one-shot cleanup after scripted events; affects whether objects
     physically exist after activation (not immediate, runs next event service).
[RU] idTarget_Remove::Event_Activate: удаляет каждую сущность из списка целей,
     ставя ей EV_Remove с задержкой 0, затем ставит EV_Remove себе, чтобы
     исчезла и сама target-сущность. Используется для одноразовой очистки после
     скриптовых событий; влияет на существование объектов после активации
     (не мгновенно — на следующей обработке событий).
@param activator [EN] Entity that activated this target / [RU] Сущность, активировавшая target
================
*/
void idTarget_Remove::Event_Activate( idEntity *activator ) {
	// [EN] Local target loop index. / [RU] Локальный индекс цикла по целям.
	int			i;
	// [EN] Local resolved target entity pointer. / [RU] Локальный указатель найденной цели.
	idEntity	*ent;

	// [EN] Loop through all target references. / [RU] Цикл по всем ссылкам на цели.
	for( i = 0; i < targets.Num(); i++ ) {
		// [EN] Resolve target pointer from entity number/spawn id placeholder. / [RU] Получить указатель цели по номеру сущности.
		ent = targets[ i ].GetEntity();
		// [EN] Target still exists? / [RU] Цель ещё существует?
		if ( ent ) {
			// [EN] Schedule target deletion at next event service (delay 0). / [RU] Запланировать удаление цели на следующей обработке событий (задержка 0).
			ent->PostEventMS( &EV_Remove, 0 );
		}
	}

	// [EN] Existing comment translated: delete our self when done. / [RU] Перевод комментария: удалить себя после завершения.
	// delete our self when done
	// [EN] Schedule this target entity's own removal. / [RU] Запланировать удаление самой target-сущности.
	PostEventMS( &EV_Remove, 0 );
}


/*
===============================================================================

idTarget_Show

===============================================================================
*/

// [EN] Register idTarget_Show class (shows targets then removes itself). / [RU] Регистрация класса idTarget_Show (показывает цели и удаляет себя).
CLASS_DECLARATION( idTarget, idTarget_Show )
	// [EN] Bind EV_Activate to idTarget_Show::Event_Activate. / [RU] Привязать EV_Activate к idTarget_Show::Event_Activate.
	EVENT( EV_Activate, idTarget_Show::Event_Activate )
// [EN] End idTarget_Show class declaration. / [RU] Конец объявления класса idTarget_Show.
END_CLASS

/*
================
idTarget_Show::Event_Activate
================
*/
/*
================
[EN] idTarget_Show::Event_Activate: calls Show() on every valid entity in
     this target's target list, making hidden/invisible entities visible
     again, then posts EV_Remove to itself. Used for revealing scripted
     objects/monsters and cleaning up the one-shot target.
[RU] idTarget_Show::Event_Activate: вызывает Show() у каждой существующей цели,
     снова делая скрытые/невидимые сущности видимыми, затем ставит EV_Remove
     себе. Используется для показа скриптовых объектов/монстров и удаления
     одноразового target.
@param activator [EN] Entity that activated this target / [RU] Сущность, активировавшая target
================
*/
void idTarget_Show::Event_Activate( idEntity *activator ) {
	// [EN] Local target loop index. / [RU] Локальный индекс цикла по целям.
	int			i;
	// [EN] Local resolved target entity pointer. / [RU] Локальный указатель найденной цели.
	idEntity	*ent;

	// [EN] Loop through all target references. / [RU] Цикл по всем ссылкам на цели.
	for( i = 0; i < targets.Num(); i++ ) {
		// [EN] Resolve target entity pointer. / [RU] Получить указатель цели.
		ent = targets[ i ].GetEntity();
		// [EN] Target still exists? / [RU] Цель ещё существует?
		if ( ent ) {
			// [EN] Make target visible / unhide it. / [RU] Сделать цель видимой / снять скрытость.
			ent->Show();
		}
	}

	// [EN] Existing comment translated: delete our self when done. / [RU] Перевод комментария: удалить себя после завершения.
	// delete our self when done
	// [EN] Schedule this target's own removal. / [RU] Запланировать удаление самой target-сущности.
	PostEventMS( &EV_Remove, 0 );
}


/*
===============================================================================

idTarget_Damage

===============================================================================
*/

// [EN] Register idTarget_Damage class (applies damage definition to targets). / [RU] Регистрация класса idTarget_Damage (наносит урон целям).
CLASS_DECLARATION( idTarget, idTarget_Damage )
	// [EN] Bind EV_Activate to idTarget_Damage::Event_Activate. / [RU] Привязать EV_Activate к idTarget_Damage::Event_Activate.
	EVENT( EV_Activate, idTarget_Damage::Event_Activate )
// [EN] End idTarget_Damage class declaration. / [RU] Конец объявления класса idTarget_Damage.
END_CLASS

/*
================
idTarget_Damage::Event_Activate
================
*/
/*
================
[EN] idTarget_Damage::Event_Activate: reads damage definition name from
     spawnarg "def_damage" (default "damage_generic") and calls
     ent->Damage(this, this, vec3_origin, damage, 1.0f, INVALID_JOINT) on every
     valid target. Inflictor and attacker are the target entity itself, damage
     direction is zero; does not remove itself. Drives scripted environmental
     damage, breakable objects and monster kills.
[RU] idTarget_Damage::Event_Activate: читает имя определения урона из spawnarg
     "def_damage" (по умолчанию "damage_generic") и вызывает
     ent->Damage(this, this, vec3_origin, damage, 1.0f, INVALID_JOINT) у каждой
     существующей цели. Inflictor и attacker — сама target-сущность, направление
     нулевое; сама не удаляется. Управляет скриптовым уроном окружения,
     ломаемыми объектами и убийством монстров.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_Damage::Event_Activate( idEntity *activator ) {
	// [EN] Local target loop index. / [RU] Локальный индекс цикла по целям.
	int			i;
	// [EN] Local damage definition name. / [RU] Локальное имя определения урона.
	const char *damage;
	// [EN] Local resolved target entity pointer. / [RU] Локальный указатель найденной цели.
	idEntity *	ent;

	// [EN] Read damage definition name with default damage_generic. / [RU] Прочитать имя урона с умолчанием damage_generic.
	damage = spawnArgs.GetString( "def_damage", "damage_generic" );
	// [EN] Loop through all targets. / [RU] Цикл по всем целям.
	for( i = 0; i < targets.Num(); i++ ) {
		// [EN] Resolve target pointer. / [RU] Получить указатель цели.
		ent = targets[ i ].GetEntity();
		// [EN] Target exists? / [RU] Цель существует?
		if ( ent ) {
			// [EN] Apply 1.0 scale damage from this entity to target at zero direction. / [RU] Нанести цели урон с множителем 1.0 от этой сущности с нулевым направлением.
			ent->Damage( this, this, vec3_origin, damage, 1.0f, INVALID_JOINT );
		}
	}
}


/*
===============================================================================

idTarget_SessionCommand

===============================================================================
*/

// [EN] Register idTarget_SessionCommand class (sets session command string). / [RU] Регистрация класса idTarget_SessionCommand (задаёт команду сессии).
CLASS_DECLARATION( idTarget, idTarget_SessionCommand )
	// [EN] Bind EV_Activate to idTarget_SessionCommand::Event_Activate. / [RU] Привязать EV_Activate к idTarget_SessionCommand::Event_Activate.
	EVENT( EV_Activate, idTarget_SessionCommand::Event_Activate )
// [EN] End idTarget_SessionCommand class declaration. / [RU] Конец объявления класса idTarget_SessionCommand.
END_CLASS

/*
================
idTarget_SessionCommand::Event_Activate
================
*/
/*
================
[EN] idTarget_SessionCommand::Event_Activate: copies spawnarg "command"
     into gameLocal.sessionCommand. The framework session reacts to this
     string after the frame (e.g. "map ...", "disconnect", "victory",
     "endofDemo"), so activation can change level or leave the game.
[RU] idTarget_SessionCommand::Event_Activate: копирует spawnarg "command" в
     gameLocal.sessionCommand. Сессия движка обрабатывает строку после кадра
     (например, "map ...", "disconnect", "victory", "endofDemo"), поэтому
     активация может сменить уровень или выйти из игры.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_SessionCommand::Event_Activate( idEntity *activator ) {
	// [EN] Set session command from spawnarg command. / [RU] Задать команду сессии из spawnarg command.
	gameLocal.sessionCommand = spawnArgs.GetString( "command" );
}


/*
===============================================================================

idTarget_EndLevel

Just a modified form of idTarget_SessionCommand
===============================================================================
*/

// [EN] Register idTarget_EndLevel class (modified session command for level end). / [RU] Регистрация класса idTarget_EndLevel (команда завершения уровня).
CLASS_DECLARATION( idTarget, idTarget_EndLevel )
	// [EN] Bind EV_Activate to idTarget_EndLevel::Event_Activate. / [RU] Привязать EV_Activate к idTarget_EndLevel::Event_Activate.
	EVENT( EV_Activate,		idTarget_EndLevel::Event_Activate )
// [EN] End idTarget_EndLevel class declaration. / [RU] Конец объявления класса idTarget_EndLevel.
END_CLASS

/*
================
idTarget_EndLevel::Event_Activate
================
*/
/*
================
[EN] idTarget_EndLevel::Event_Activate: builds level-end session command.
     Existing banner prose translated: "Just a modified form of
     idTarget_SessionCommand." If spawnarg "endOfGame" is true, sets cvar
     g_nightmare = true and sessionCommand "endofDemo" (ID_DEMO_BUILD) or
     "disconnect" (normal build), then returns. Otherwise reads required
     "nextMap"; if missing prints log and returns. Uses "devmap " prefix when
     spawnarg "devmap" is nonzero, else "map ", then appends nextMap.
[RU] idTarget_EndLevel::Event_Activate: собирает команду конца уровня. Перевод
     баннера: «просто изменённая форма idTarget_SessionCommand». Если
     spawnarg "endOfGame" истинен — ставит cvar g_nightmare = true и
     sessionCommand "endofDemo" (ID_DEMO_BUILD) или "disconnect" (обычная
     сборка), затем выход. Иначе читает обязательный "nextMap"; если его нет —
     пишет лог и выходит. При ненулевом "devmap" префикс "devmap ", иначе
     "map ", затем дописывает nextMap.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_EndLevel::Event_Activate( idEntity *activator ) {
	// [EN] Local string receiving nextMap spawnarg. / [RU] Локальная строка для spawnarg nextMap.
	idStr nextMap;

// [EN] Demo build variant of end-game handling. / [RU] Демо-вариант обработки конца игры.
#ifdef ID_DEMO_BUILD
	// [EN] End-of-game requested? / [RU] Запрошен конец игры?
	if ( spawnArgs.GetBool( "endOfGame" ) ) {
		// [EN] Set g_nightmare cvar true for ending. / [RU] Установить cvar g_nightmare в true для концовки.
		cvarSystem->SetCVarBool( "g_nightmare", true );
		// [EN] Demo build ends with endofDemo command. / [RU] Демо-сборка завершается командой endofDemo.
		gameLocal.sessionCommand = "endofDemo";
		// [EN] Stop processing after end-of-game. / [RU] Остановить обработку после конца игры.
		return;
	}
// [EN] Normal (non-demo) build end-game handling. / [RU] Обычная (не демо) обработка конца игры.
#else
	// [EN] End-of-game requested? / [RU] Запрошен конец игры?
	if ( spawnArgs.GetBool( "endOfGame" ) ) {
		// [EN] Set g_nightmare cvar true. / [RU] Установить cvar g_nightmare в true.
		cvarSystem->SetCVarBool( "g_nightmare", true );
		// [EN] Normal build ends by disconnecting to menu. / [RU] Обычная сборка завершается отключением в меню.
		gameLocal.sessionCommand = "disconnect";
		// [EN] Stop processing. / [RU] Остановить обработку.
		return;
	}
// [EN] End demo/normal build conditional. / [RU] Конец условия демо/обычной сборки.
#endif
	// [EN] Read required nextMap; returns false if key empty/missing. / [RU] Прочитать обязательный nextMap; false если ключ пуст/отсутствует.
	if ( !spawnArgs.GetString( "nextMap", "", nextMap ) ) {
		// [EN] Log missing nextMap (stock text mentions SessionCommand). / [RU] Лог отсутствия nextMap (в оригинале текст упоминает SessionCommand).
		gameLocal.Printf( "idTarget_SessionCommand::Event_Activate: no nextMap key\n" );
		// [EN] Abort without session command. / [RU] Прервать без команды сессии.
		return;
	}

	// [EN] Special devmap launch requested? / [RU] Запрошен специальный запуск devmap?
	if ( spawnArgs.GetInt( "devmap", "0" ) ) {
		// [EN] Prefix devmap; existing inline comment translated: only for special demos. / [RU] Префикс devmap; перевод встроенного комментария: только для специальных демо.
		gameLocal.sessionCommand = "devmap ";	// only for special demos
	// [EN] Regular map launch. / [RU] Обычный запуск карты.
	} else {
		// [EN] Prefix normal map command. / [RU] Префикс обычной команды map.
		gameLocal.sessionCommand = "map ";
	}

	// [EN] Append next map name to command. / [RU] Дописать имя следующей карты к команде.
	gameLocal.sessionCommand += nextMap;
}


/*
===============================================================================

idTarget_WaitForButton

===============================================================================
*/

// [EN] Register idTarget_WaitForButton class (waits for attack press). / [RU] Регистрация класса idTarget_WaitForButton (ждёт нажатия атаки).
CLASS_DECLARATION( idTarget, idTarget_WaitForButton )
	// [EN] Bind EV_Activate to idTarget_WaitForButton::Event_Activate. / [RU] Привязать EV_Activate к idTarget_WaitForButton::Event_Activate.
	EVENT( EV_Activate, idTarget_WaitForButton::Event_Activate )
// [EN] End idTarget_WaitForButton class declaration. / [RU] Конец объявления класса idTarget_WaitForButton.
END_CLASS

/*
================
idTarget_WaitForButton::Event_Activate
================
*/
/*
================
[EN] idTarget_WaitForButton::Event_Activate: toggles waiting mode. If
     TH_THINK is already set, removes TH_THINK (cancels wait); otherwise sets
     cinematic=true (so it works during cutscenes) and enables TH_THINK to
     start watching for player attack in Think(). Controls scripted "press
     fire/attack to continue" pauses in single-player set pieces.
[RU] idTarget_WaitForButton::Event_Activate: переключает режим ожидания. Если
     TH_THINK уже установлен, снимает его (отмена ожидания); иначе ставит
     cinematic=true (работает в кат-сценах) и включает TH_THINK, чтобы Think()
     следил за нажатием атаки игроком. Управляет скриптовыми паузами
     «нажмите атаку, чтобы продолжить» в одиночной игре.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_WaitForButton::Event_Activate( idEntity *activator ) {
	// [EN] Currently waiting (TH_THINK active)? / [RU] Сейчас в режиме ожидания (TH_THINK активен)?
	if ( thinkFlags & TH_THINK ) {
		// [EN] Stop thinking and cancel wait. / [RU] Остановить think и отменить ожидание.
		BecomeInactive( TH_THINK );
	// [EN] Not waiting yet. / [RU] Ещё не ждём.
	} else {
		// [EN] Existing comment translated: always allow during cinematics. / [RU] Перевод комментария: разрешить всегда, в том числе в кат-сценах.
		// always allow during cinematics
		// [EN] Mark cinematic so player input/think is allowed during cutscene. / [RU] Пометить cinematic, чтобы работать во время кат-сцены.
		cinematic = true;
		// [EN] Enable Think ticking to watch attack button. / [RU] Включить Think для отслеживания кнопки атаки.
		BecomeActive( TH_THINK );
	}
}

/*
================
idTarget_WaitForButton::Think
================
*/
/*
================
[EN] idTarget_WaitForButton::Think: while TH_THINK is active, checks local
     player's buttons: condition `( !player->oldButtons & BUTTON_ATTACK ) &&
     ( player->usercmd.buttons & BUTTON_ATTACK )` detects a fresh attack press
     (note C precedence: ! binds to oldButtons before &, stock logic), then
     clears BUTTON_ATTACK from usercmd, stops TH_THINK and calls
     ActivateTargets(player). If not thinking, clears TH_ALL. Consumes the
     attack press so it does not fire a weapon and gates scripted cutscene
     progression.
[RU] idTarget_WaitForButton::Think: пока TH_THINK активен, проверяет кнопки
     локального игрока: условие `( !player->oldButtons & BUTTON_ATTACK ) &&
     ( player->usercmd.buttons & BUTTON_ATTACK )` ловит свежее нажатие атаки
     (приоритет C: ! применяется к oldButtons до &, как в оригинале), затем
     гасит BUTTON_ATTACK в usercmd, снимает TH_THINK и вызывает
     ActivateTargets(player). Если не думает — сбрасывает TH_ALL. Поглощает
     нажатие, чтобы не выстрелить, и управляет продолжением кат-сцен.
================
*/
void idTarget_WaitForButton::Think( void ) {
	// [EN] Local pointer to single-player local player. / [RU] Локальный указатель локального игрока.
	idPlayer *player;

	// [EN] Waiting is active? / [RU] Ожидание активно?
	if ( thinkFlags & TH_THINK ) {
		// [EN] Get local player entity. / [RU] Получить сущность локального игрока.
		player = gameLocal.GetLocalPlayer();
		// [EN] Player exists and attack is newly pressed this command? / [RU] Игрок есть и атака нажата в этой команде впервые?
		if ( player && ( !player->oldButtons & BUTTON_ATTACK ) && ( player->usercmd.buttons & BUTTON_ATTACK ) ) {
			// [EN] Consume attack bit so the press does not fire the weapon. / [RU] Погасить бит атаки, чтобы не выстрелить.
			player->usercmd.buttons &= ~BUTTON_ATTACK;
			// [EN] Stop waiting. / [RU] Остановить ожидание.
			BecomeInactive( TH_THINK );
			// [EN] Activate all targets with player as activator. / [RU] Активировать все цели, передав игрока как активатора.
			ActivateTargets( player );
		}
	// [EN] Not in waiting state. / [RU] Не в состоянии ожидания.
	} else {
		// [EN] Clear all think flags. / [RU] Сбросить все флаги think.
		BecomeInactive( TH_ALL );
	}
}


/*
===============================================================================

idTarget_SetGlobalShaderParm

===============================================================================
*/

// [EN] Register idTarget_SetGlobalShaderTime class; note original banner above says idTarget_SetGlobalShaderParm (mismatch preserved). / [RU] Регистрация класса idTarget_SetGlobalShaderTime; баннер выше по ошибке гласит idTarget_SetGlobalShaderParm (несоответствие оригинала).
CLASS_DECLARATION( idTarget, idTarget_SetGlobalShaderTime )
// [EN] Bind EV_Activate to idTarget_SetGlobalShaderTime::Event_Activate. / [RU] Привязать EV_Activate к idTarget_SetGlobalShaderTime::Event_Activate.
EVENT( EV_Activate,	idTarget_SetGlobalShaderTime::Event_Activate )
// [EN] End idTarget_SetGlobalShaderTime class declaration. / [RU] Конец объявления класса idTarget_SetGlobalShaderTime.
END_CLASS

/*
================
idTarget_SetGlobalShaderTime::Event_Activate
================
*/
/*
================
[EN] idTarget_SetGlobalShaderTime::Event_Activate: reads integer spawnarg
     "globalParm" and, if in [0, MAX_GLOBAL_SHADER_PARMS), writes
     -MS2SEC(gameLocal.time) (negative current time in seconds) into
     gameLocal.globalShaderParms[parm]. Used by materials reading global time
     parameter to restart/resync animated textures/effects.
[RU] idTarget_SetGlobalShaderTime::Event_Activate: читает целый spawnarg
     "globalParm" и, если он в [0, MAX_GLOBAL_SHADER_PARMS), пишет
     -MS2SEC(gameLocal.time) (отрицательное текущее время в секундах) в
     gameLocal.globalShaderParms[parm]. Используется материалами с глобальным
     параметром времени для перезапуска/синхронизации анимации.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_SetGlobalShaderTime::Event_Activate( idEntity *activator ) {
	// [EN] Local global shader parameter index. / [RU] Локальный индекс глобального параметра шейдера.
	int parm = spawnArgs.GetInt( "globalParm" );
	// [EN] Negative game time in seconds for shader clock. / [RU] Отрицательное игровое время в секундах для часов шейдера.
	float time = -MS2SEC( gameLocal.time );
	// [EN] Parameter index within valid range? / [RU] Индекс параметра в допустимом диапазоне?
	if ( parm >= 0 && parm < MAX_GLOBAL_SHADER_PARMS ) {
		// [EN] Write shader time offset. / [RU] Записать смещение времени шейдера.
		gameLocal.globalShaderParms[parm] = time;
	}
}

/*
===============================================================================

idTarget_SetShaderParm

===============================================================================
*/

// [EN] Register idTarget_SetShaderParm class (sets colors/shader parms on targets). / [RU] Регистрация класса idTarget_SetShaderParm (задаёт цвета/параметры шейдера целям).
CLASS_DECLARATION( idTarget, idTarget_SetShaderParm )
	// [EN] Bind EV_Activate to idTarget_SetShaderParm::Event_Activate. / [RU] Привязать EV_Activate к idTarget_SetShaderParm::Event_Activate.
	EVENT( EV_Activate,	idTarget_SetShaderParm::Event_Activate )
// [EN] End idTarget_SetShaderParm class declaration. / [RU] Конец объявления класса idTarget_SetShaderParm.
END_CLASS

/*
================
idTarget_SetShaderParm::Event_Activate
================
*/
/*
================
[EN] idTarget_SetShaderParm::Event_Activate: applies spawnarg "_color"
     (default "1 1 1") to every valid target via SetColor(r,g,b); then for
     each parmnum in [0, MAX_ENTITY_SHADER_PARMS) checks optional spawnarg
     "shaderParm<N>" float and calls ent->SetShaderParm(parmnum, value) on all
     targets. If spawnarg "toggle" is true and value is exactly 0 or 1, flips
     it (0<->1) and writes back into this target's spawnArgs so next activation
     toggles again. Controls material animation/color states and switchable
     visual effects (e.g. console screens, lights, forcefields).
[RU] idTarget_SetShaderParm::Event_Activate: применяет spawnarg "_color"
     (по умолчанию "1 1 1") ко всем целям через SetColor(r,g,b); затем для
     каждого parmnum в [0, MAX_ENTITY_SHADER_PARMS) проверяет необязательный
     spawnarg "shaderParm<N>" и вызывает ent->SetShaderParm(parmnum, value) у
     всех целей. Если spawnarg "toggle" истинен и value равно 0 или 1,
     переворачивает (0<->1) и записывает обратно в spawnArgs этого target,
     чтобы следующая активация снова переключила. Управляет анимацией
     материалов/цветом и переключаемыми эффектами (экраны, свет, поля).
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_SetShaderParm::Event_Activate( idEntity *activator ) {
	// [EN] Local target loop index. / [RU] Локальный индекс цикла по целям.
	int			i;
	// [EN] Local resolved target entity pointer. / [RU] Локальный указатель найденной цели.
	idEntity *	ent;
	// [EN] Local shader parameter value. / [RU] Локальное значение параметра шейдера.
	float		value;
	// [EN] Local color vector from _color spawnarg. / [RU] Локальный вектор цвета из spawnarg _color.
	idVec3		color;
	// [EN] Local shader parameter number loop index. / [RU] Локальный индекс номера параметра шейдера.
	int			parmnum;

	// [EN] Existing comment translated: set the color on the targets. / [RU] Перевод комментария: задать цвет целям.
	// set the color on the targets
	// [EN] _color spawnarg present (default 1 1 1)? / [RU] Есть spawnarg _color (по умолчанию 1 1 1)?
	if ( spawnArgs.GetVector( "_color", "1 1 1", color ) ) {
		// [EN] Loop over targets. / [RU] Цикл по целям.
		for( i = 0; i < targets.Num(); i++ ) {
			// [EN] Resolve target entity. / [RU] Получить сущность цели.
			ent = targets[ i ].GetEntity();
			// [EN] Target exists? / [RU] Цель существует?
			if ( ent ) {
				// [EN] Apply RGB color to target render entity. / [RU] Применить RGB-цвет к сущности рендера цели.
				ent->SetColor( color[ 0 ], color[ 1 ], color[ 2 ] );
			}
		}
	}

	// [EN] Existing comment translated: set any shader parms on the targets. / [RU] Перевод комментария: задать любые параметры шейдера целям.
	// set any shader parms on the targets
	// [EN] Scan all possible per-entity shader parameter slots. / [RU] Пройти все возможные слоты параметров шейдера сущности.
	for( parmnum = 0; parmnum < MAX_ENTITY_SHADER_PARMS; parmnum++ ) {
		// [EN] Optional spawnarg shaderParmN present as float (default 0)? / [RU] Необязательный spawnarg shaderParmN задан числом (по умолчанию 0)?
		if ( spawnArgs.GetFloat( va( "shaderParm%d", parmnum ), "0", value ) ) {
			// [EN] Loop over target entities. / [RU] Цикл по сущностям-целям.
			for( i = 0; i < targets.Num(); i++ ) {
				// [EN] Resolve target entity. / [RU] Получить сущность цели.
				ent = targets[ i ].GetEntity();
				// [EN] Target exists? / [RU] Цель существует?
				if ( ent ) {
					// [EN] Set parameter parmnum on target. / [RU] Задать параметр parmnum цели.
					ent->SetShaderParm( parmnum, value );
				}
			}
			// [EN] Toggle mode and value is boolean 0 or 1? / [RU] Режим toggle и значение 0 или 1?
			if (spawnArgs.GetBool("toggle") && (value == 0 || value == 1)) {
				// [EN] Local int copy of value. / [RU] Локальная целая копия значения.
				int val = value;
				// [EN] Flip 0<->1. / [RU] Перевернуть 0<->1.
				val ^= 1;
				// [EN] Write flipped value back to float variable. / [RU] Вернуть перевёрнутое значение в float.
				value = val;
				// [EN] Persist toggled value in target's spawnArgs for next activation. / [RU] Сохранить перевёрнутое значение в spawnArgs target для следующей активации.
				spawnArgs.SetFloat(va("shaderParm%d", parmnum), value);
			}
		}
	}
}


/*
===============================================================================

idTarget_SetShaderTime

===============================================================================
*/

// [EN] Register idTarget_SetShaderTime class (synchronizes shader time on targets). / [RU] Регистрация класса idTarget_SetShaderTime (синхронизирует время шейдера целей).
CLASS_DECLARATION( idTarget, idTarget_SetShaderTime )
	// [EN] Bind EV_Activate to idTarget_SetShaderTime::Event_Activate. / [RU] Привязать EV_Activate к idTarget_SetShaderTime::Event_Activate.
	EVENT( EV_Activate,	idTarget_SetShaderTime::Event_Activate )
// [EN] End idTarget_SetShaderTime class declaration. / [RU] Конец объявления класса idTarget_SetShaderTime.
END_CLASS

/*
================
idTarget_SetShaderTime::Event_Activate
================
*/
/*
================
[EN] idTarget_SetShaderTime::Event_Activate: computes time =
     -MS2SEC(gameLocal.time) (negative seconds) and for each valid target
     calls ent->SetShaderParm(SHADERPARM_TIMEOFFSET, time); if the target is an
     idLight, also calls SetLightParm(SHADERPARM_TIMEOFFSET, time) because
     lights keep separate light shader params. Resets material/light animation
     clocks to current game time.
[RU] idTarget_SetShaderTime::Event_Activate: вычисляет time =
     -MS2SEC(gameLocal.time) (отрицательные секунды) и каждой существующей
     цели ставит ent->SetShaderParm(SHADERPARM_TIMEOFFSET, time); если цель —
     idLight, дополнительно SetLightParm(SHADERPARM_TIMEOFFSET, time), так как
     у света отдельные параметры шейдера. Сбрасывает часы анимации
     материала/света на текущее игровое время.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_SetShaderTime::Event_Activate( idEntity *activator ) {
	// [EN] Local target loop index. / [RU] Локальный индекс цикла по целям.
	int			i;
	// [EN] Local resolved target entity pointer. / [RU] Локальный указатель найденной цели.
	idEntity *	ent;
	// [EN] Local shader time offset in seconds. / [RU] Локальное смещение времени шейдера в секундах.
	float		time;

	// [EN] Current negative game time in seconds. / [RU] Текущее отрицательное игровое время в секундах.
	time = -MS2SEC( gameLocal.time );
	// [EN] Loop over all targets. / [RU] Цикл по всем целям.
	for( i = 0; i < targets.Num(); i++ ) {
		// [EN] Resolve target entity. / [RU] Получить сущность цели.
		ent = targets[ i ].GetEntity();
		// [EN] Target exists? / [RU] Цель существует?
		if ( ent ) {
			// [EN] Set target's time-offset shader parameter. / [RU] Задать параметр смещения времени шейдера цели.
			ent->SetShaderParm( SHADERPARM_TIMEOFFSET, time );
			// [EN] Is target a light entity? / [RU] Цель — сущность света?
			if ( ent->IsType( idLight::Type ) ) {
				// [EN] Also update light-specific parameter with same time offset. / [RU] Также обновить параметр света тем же смещением.
				static_cast<idLight *>(ent)->SetLightParm( SHADERPARM_TIMEOFFSET, time );
			}
		}
	}
}

/*
===============================================================================

idTarget_FadeEntity

===============================================================================
*/

// [EN] Register idTarget_FadeEntity class (time-based color fade of targets). / [RU] Регистрация класса idTarget_FadeEntity (плавная смена цвета целей).
CLASS_DECLARATION( idTarget, idTarget_FadeEntity )
	// [EN] Bind EV_Activate to idTarget_FadeEntity::Event_Activate. / [RU] Привязать EV_Activate к idTarget_FadeEntity::Event_Activate.
	EVENT( EV_Activate,				idTarget_FadeEntity::Event_Activate )
// [EN] End idTarget_FadeEntity class declaration. / [RU] Конец объявления класса idTarget_FadeEntity.
END_CLASS

/*
================
idTarget_FadeEntity::idTarget_FadeEntity
================
*/
/*
================
[EN] idTarget_FadeEntity::idTarget_FadeEntity: constructor zeroes starting
     color fadeFrom, start time fadeStart and end time fadeEnd. Actual fade is
     configured on EV_Activate from the first target's color and "fadetime".
[RU] idTarget_FadeEntity::idTarget_FadeEntity: конструктор обнуляет стартовый
     цвет fadeFrom, время начала fadeStart и конца fadeEnd. Реальный запуск
     настраивается в EV_Activate по цвету первой цели и "fadetime".
================
*/
idTarget_FadeEntity::idTarget_FadeEntity( void ) {
	// [EN] Zero starting RGBA color. / [RU] Обнулить стартовый цвет RGBA.
	fadeFrom.Zero();
	// [EN] Zero fade start timestamp. / [RU] Обнулить время начала затухания.
	fadeStart = 0;
	// [EN] Zero fade end timestamp. / [RU] Обнулить время окончания затухания.
	fadeEnd = 0;
}

/*
================
idTarget_FadeEntity::Save
================
*/
/*
================
[EN] idTarget_FadeEntity::Save: writes current fadeFrom color, fadeStart and
     fadeEnd into the savegame so a saved mid-fade continues correctly after
     loading.
[RU] idTarget_FadeEntity::Save: записывает текущий цвет fadeFrom, время начала
     fadeStart и окончания fadeEnd в сохранение, чтобы начатый fade корректно
     продолжился после загрузки.
@param savefile [EN] Savegame writer / [RU] Объект записи сохранения
================
*/
void idTarget_FadeEntity::Save( idSaveGame *savefile ) const {
	// [EN] Save starting color. / [RU] Сохранить стартовый цвет.
	savefile->WriteVec4( fadeFrom );
	// [EN] Save fade start time. / [RU] Сохранить время начала.
	savefile->WriteInt( fadeStart );
	// [EN] Save fade end time. / [RU] Сохранить время окончания.
	savefile->WriteInt( fadeEnd );
}

/*
================
idTarget_FadeEntity::Restore
================
*/
/*
================
[EN] idTarget_FadeEntity::Restore: reads fadeFrom, fadeStart and fadeEnd back
     from savegame, mirroring Save so Think can resume interpolation.
[RU] idTarget_FadeEntity::Restore: читает fadeFrom, fadeStart и fadeEnd
     обратно из сохранения (зеркало Save), чтобы Think продолжил интерполяцию.
@param savefile [EN] Savegame reader / [RU] Объект чтения сохранения
================
*/
void idTarget_FadeEntity::Restore( idRestoreGame *savefile ) {
	// [EN] Restore starting color. / [RU] Восстановить стартовый цвет.
	savefile->ReadVec4( fadeFrom );
	// [EN] Restore fade start time. / [RU] Восстановить время начала.
	savefile->ReadInt( fadeStart );
	// [EN] Restore fade end time. / [RU] Восстановить время окончания.
	savefile->ReadInt( fadeEnd );
}

/*
================
idTarget_FadeEntity::Event_Activate
================
*/
/*
================
[EN] idTarget_FadeEntity::Event_Activate: starts a color fade toward this
     target entity's own color. Returns if no targets. Sets cinematic=true so
     it also runs in cutscenes, enables TH_THINK, captures the first valid
     target's current color into fadeFrom (ent initialized to this), sets
     fadeStart = gameLocal.time and fadeEnd = now + SEC2MS("fadetime"). Think
     then lerps colors each frame and stops at fadeEnd.
[RU] idTarget_FadeEntity::Event_Activate: запускает смену цвета к цвету самой
     target-сущности. Выходит без целей. Ставит cinematic=true для кат-сцен,
     включает TH_THINK, запоминает текущий цвет первой существующей цели в
     fadeFrom (ent изначально this), задаёт fadeStart = gameLocal.time и
     fadeEnd = сейчас + SEC2MS("fadetime"). Think затем интерполирует цвет и
     останавливается на fadeEnd.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_FadeEntity::Event_Activate( idEntity *activator ) {
	// [EN] Local target entity pointer. / [RU] Локальный указатель цели.
	idEntity *ent;
	// [EN] Local target loop index. / [RU] Локальный индекс цикла по целям.
	int i;

	// [EN] No targets configured? / [RU] Цели не заданы?
	if ( !targets.Num() ) {
		// [EN] Nothing to fade. / [RU] Нечего менять цвет.
		return;
	}

	// [EN] Existing comment translated: always allow during cinematics. / [RU] Перевод комментария: разрешить всегда, в том числе в кат-сценах.
	// always allow during cinematics
	// [EN] Mark as cinematic-safe. / [RU] Пометить как работающий в кат-сценах.
	cinematic = true;
	// [EN] Enable per-frame Think. / [RU] Включить ежекадровый Think.
	BecomeActive( TH_THINK );

	// [EN] Default source entity is this target itself. / [RU] Исходная сущность по умолчанию — сам target.
	ent = this;
	// [EN] Loop over targets to find first valid one. / [RU] Цикл по целям для поиска первой существующей.
	for( i = 0; i < targets.Num(); i++ ) {
		// [EN] Resolve target entity. / [RU] Получить сущность цели.
		ent = targets[ i ].GetEntity();
		// [EN] Target exists? / [RU] Цель существует?
		if ( ent ) {
			// [EN] Capture target's current RGBA color as fade start. / [RU] Запомнить текущий цвет цели как старт.
			ent->GetColor( fadeFrom );
			// [EN] Only first valid target's color is used. / [RU] Используется цвет только первой подходящей цели.
			break;
		}
	}

	// [EN] Fade starts at current game time. / [RU] Затухание начинается с текущего игрового времени.
	fadeStart = gameLocal.time;
	// [EN] Fade ends after fadetime seconds converted to milliseconds. / [RU] Затухание завершается через fadetime секунд в миллисекундах.
	fadeEnd = gameLocal.time + SEC2MS( spawnArgs.GetFloat( "fadetime" ) );
}

/*
================
idTarget_FadeEntity::Think
================
*/
/*
================
[EN] idTarget_FadeEntity::Think: while TH_THINK is active, reads this target
     entity's current color into fadeTo. If gameLocal.time >= fadeEnd uses
     fadeTo directly and stops TH_THINK; otherwise computes linear fraction
     (time - fadeStart)/(fadeEnd - fadeStart) and lerps color from fadeFrom to
     fadeTo. Applies resulting color to every valid target via SetColor. If not
     thinking, clears TH_ALL. Produces smooth scripted color transitions.
[RU] idTarget_FadeEntity::Think: пока TH_THINK активен, читает текущий цвет
     target в fadeTo. При gameLocal.time >= fadeEnd использует fadeTo и снимает
     TH_THINK; иначе считает долю (time - fadeStart)/(fadeEnd - fadeStart) и
     интерполирует цвет от fadeFrom к fadeTo. Применяет цвет к каждой цели через
     SetColor. Если не думает — сбрасывает TH_ALL. Даёт плавные скриптовые
     переходы цвета.
================
*/
void idTarget_FadeEntity::Think( void ) {
	// [EN] Local target loop index. / [RU] Локальный индекс цикла по целям.
	int			i;
	// [EN] Local resolved target entity pointer. / [RU] Локальный указатель найденной цели.
	idEntity	*ent;
	// [EN] Local current interpolated RGBA color. / [RU] Локальный текущий интерполированный цвет RGBA.
	idVec4		color;
	// [EN] Local destination RGBA color from this target entity. / [RU] Локальный конечный цвет RGBA самой target-сущности.
	idVec4		fadeTo;
	// [EN] Local interpolation fraction 0..1. / [RU] Локальная доля интерполяции 0..1.
	float		frac;

	// [EN] Fade is actively thinking? / [RU] Затухание активно?
	if ( thinkFlags & TH_THINK ) {
		// [EN] Read this target entity's own color as destination. / [RU] Прочитать собственный цвет target как конечный.
		GetColor( fadeTo );
		// [EN] Fade end time reached? / [RU] Время окончания достигнуто?
		if ( gameLocal.time >= fadeEnd ) {
			// [EN] Use exact final color. / [RU] Использовать точный конечный цвет.
			color = fadeTo;
			// [EN] Stop thinking after finishing fade. / [RU] Остановить think после завершения.
			BecomeInactive( TH_THINK );
		// [EN] Still interpolating. / [RU] Ещё интерполируем.
		} else {
			// [EN] Fraction of elapsed fade time; division assumes fadeEnd > fadeStart. / [RU] Доля прошедшего времени; деление предполагает fadeEnd > fadeStart.
			frac = ( float )( gameLocal.time - fadeStart ) / ( float )( fadeEnd - fadeStart );
			// [EN] Linear interpolate color from start color to destination by frac. / [RU] Линейно интерполировать цвет от старта к цели по frac.
			color.Lerp( fadeFrom, fadeTo, frac );
		}

		// [EN] Existing comment translated: set the color on the targets. / [RU] Перевод комментария: задать цвет целям.
		// set the color on the targets
		// [EN] Loop over all targets. / [RU] Цикл по всем целям.
		for( i = 0; i < targets.Num(); i++ ) {
			// [EN] Resolve target entity. / [RU] Получить сущность цели.
			ent = targets[ i ].GetEntity();
			// [EN] Target exists? / [RU] Цель существует?
			if ( ent ) {
				// [EN] Apply interpolated RGBA color to target. / [RU] Применить интерполированный цвет RGBA к цели.
				ent->SetColor( color );
			}
		}
	// [EN] Not actively thinking. / [RU] Не в активном think.
	} else {
		// [EN] Clear all think flags to finish. / [RU] Сбросить все флаги think для завершения.
		BecomeInactive( TH_ALL );
	}
}

/*
===============================================================================

idTarget_LightFadeIn

===============================================================================
*/

// [EN] Register idTarget_LightFadeIn class (fades lights in over fadetime). / [RU] Регистрация класса idTarget_LightFadeIn (плавно включает свет).
CLASS_DECLARATION( idTarget, idTarget_LightFadeIn )
	// [EN] Bind EV_Activate to idTarget_LightFadeIn::Event_Activate. / [RU] Привязать EV_Activate к idTarget_LightFadeIn::Event_Activate.
	EVENT( EV_Activate,				idTarget_LightFadeIn::Event_Activate )
// [EN] End idTarget_LightFadeIn class declaration. / [RU] Конец объявления класса idTarget_LightFadeIn.
END_CLASS

/*
================
idTarget_LightFadeIn::Event_Activate
================
*/
/*
================
[EN] idTarget_LightFadeIn::Event_Activate: returns if no targets. Reads
     "fadetime" seconds from spawnArgs and iterates targets: skips NULL
     entities; for idLight targets calls light->FadeIn(time) to ramp brightness
     up; for non-light targets prints a diagnostic with target/targeted names.
     Used for scripted light reveals and ambiance changes.
[RU] idTarget_LightFadeIn::Event_Activate: выходит без целей. Читает
     "fadetime" секунд из spawnArgs и обходит цели: пропускает NULL; для
     idLight вызывает light->FadeIn(time) (плавное включение); для не-света
     печатает диагностику с именами. Используется для скриптового появления
     света и смены атмосферы.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_LightFadeIn::Event_Activate( idEntity *activator ) {
	// [EN] Local resolved target entity pointer. / [RU] Локальный указатель найденной цели.
	idEntity *ent;
	// [EN] Local light target pointer. / [RU] Локальный указатель цели-света.
	idLight *light;
	// [EN] Local target loop index. / [RU] Локальный индекс цикла по целям.
	int i;
	// [EN] Local fade duration in seconds. / [RU] Локальная длительность включения в секундах.
	float time;

	// [EN] No targets? / [RU] Целей нет?
	if ( !targets.Num() ) {
		// [EN] Nothing to fade. / [RU] Нечего включать.
		return;
	}

	// [EN] Read fadetime spawnarg (seconds). / [RU] Прочитать spawnarg fadetime (секунды).
	time = spawnArgs.GetFloat( "fadetime" );
	// [EN] Default entity pointer is this target. / [RU] Указатель сущности по умолчанию — сам target.
	ent = this;
	// [EN] Loop over all targets. / [RU] Цикл по всем целям.
	for( i = 0; i < targets.Num(); i++ ) {
		// [EN] Resolve target entity. / [RU] Получить сущность цели.
		ent = targets[ i ].GetEntity();
		// [EN] Missing target? / [RU] Цель отсутствует?
		if ( !ent ) {
			// [EN] Skip invalid target. / [RU] Пропустить некорректную цель.
			continue;
		}
		// [EN] Is target a light? / [RU] Цель — свет?
		if ( ent->IsType( idLight::Type ) ) {
			// [EN] Cast entity to light. / [RU] Привести сущность к свету.
			light = static_cast<idLight *>( ent );
			// [EN] Start light fade-in over time seconds. / [RU] Запустить плавное включение света за time секунд.
			light->FadeIn( time );
		// [EN] Target is not a light. / [RU] Цель — не свет.
		} else {
			// [EN] Print diagnostic about non-light target. / [RU] Напечатать диагностику о не-световой цели.
			gameLocal.Printf( "'%s' targets non-light '%s'", name.c_str(), ent->GetName() );
		}
	}
}

/*
===============================================================================

idTarget_LightFadeOut

===============================================================================
*/

// [EN] Register idTarget_LightFadeOut class (fades lights out over fadetime). / [RU] Регистрация класса idTarget_LightFadeOut (плавно гасит свет).
CLASS_DECLARATION( idTarget, idTarget_LightFadeOut )
	// [EN] Bind EV_Activate to idTarget_LightFadeOut::Event_Activate. / [RU] Привязать EV_Activate к idTarget_LightFadeOut::Event_Activate.
	EVENT( EV_Activate,				idTarget_LightFadeOut::Event_Activate )
// [EN] End idTarget_LightFadeOut class declaration. / [RU] Конец объявления класса idTarget_LightFadeOut.
END_CLASS

/*
================
idTarget_LightFadeOut::Event_Activate
================
*/
/*
================
[EN] idTarget_LightFadeOut::Event_Activate: returns if no targets. Reads
     "fadetime" seconds and iterates targets: skips NULL; for idLight calls
     light->FadeOut(time) to ramp brightness down; for non-light targets prints
     diagnostic. Used for scripted darkness/ambush transitions and turning
     lights off with a smooth fade.
[RU] idTarget_LightFadeOut::Event_Activate: выходит без целей. Читает
     "fadetime" секунд и обходит цели: пропускает NULL; для idLight вызывает
     light->FadeOut(time) (плавное выключение); для не-света печатает
     диагностику. Используется для скриптовой темноты/засад и плавного
     выключения света.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_LightFadeOut::Event_Activate( idEntity *activator ) {
	// [EN] Local resolved target entity pointer. / [RU] Локальный указатель найденной цели.
	idEntity *ent;
	// [EN] Local light target pointer. / [RU] Локальный указатель цели-света.
	idLight *light;
	// [EN] Local target loop index. / [RU] Локальный индекс цикла по целям.
	int i;
	// [EN] Local fade duration in seconds. / [RU] Локальная длительность выключения в секундах.
	float time;

	// [EN] No targets? / [RU] Целей нет?
	if ( !targets.Num() ) {
		// [EN] Nothing to fade. / [RU] Нечего гасить.
		return;
	}

	// [EN] Read fadetime spawnarg (seconds). / [RU] Прочитать spawnarg fadetime (секунды).
	time = spawnArgs.GetFloat( "fadetime" );
	// [EN] Default entity pointer is this target. / [RU] Указатель сущности по умолчанию — сам target.
	ent = this;
	// [EN] Loop over all targets. / [RU] Цикл по всем целям.
	for( i = 0; i < targets.Num(); i++ ) {
		// [EN] Resolve target entity. / [RU] Получить сущность цели.
		ent = targets[ i ].GetEntity();
		// [EN] Missing target? / [RU] Цель отсутствует?
		if ( !ent ) {
			// [EN] Skip invalid target. / [RU] Пропустить некорректную цель.
			continue;
		}
		// [EN] Is target a light? / [RU] Цель — свет?
		if ( ent->IsType( idLight::Type ) ) {
			// [EN] Cast entity to light. / [RU] Привести сущность к свету.
			light = static_cast<idLight *>( ent );
			// [EN] Start light fade-out over time seconds. / [RU] Запустить плавное выключение света за time секунд.
			light->FadeOut( time );
		// [EN] Target is not a light. / [RU] Цель — не свет.
		} else {
			// [EN] Print diagnostic about non-light target. / [RU] Напечатать диагностику о не-световой цели.
			gameLocal.Printf( "'%s' targets non-light '%s'", name.c_str(), ent->GetName() );
		}
	}
}

/*
===============================================================================

idTarget_Give

===============================================================================
*/

// [EN] Register idTarget_Give class (gives item entityDefs to player). / [RU] Регистрация класса idTarget_Give (выдаёт предметы игроку).
CLASS_DECLARATION( idTarget, idTarget_Give )
	// [EN] Bind EV_Activate to idTarget_Give::Event_Activate. / [RU] Привязать EV_Activate к idTarget_Give::Event_Activate.
	EVENT( EV_Activate,				idTarget_Give::Event_Activate )
// [EN] End idTarget_Give class declaration. / [RU] Конец объявления класса idTarget_Give.
END_CLASS

/*
================
idTarget_Give::Spawn
================
*/
/*
================
[EN] idTarget_Give::Spawn: if spawnarg "onSpawn" is true, posts EV_Activate
     with 50 ms delay so the target gives its items shortly after map start.
     Used for starting inventory on scripted intro maps.
[RU] idTarget_Give::Spawn: если spawnarg "onSpawn" истинен, ставит
     EV_Activate с задержкой 50 мс, чтобы target выдал предметы вскоре после
     старта карты. Используется для стартового инвентаря на скриптовых картах.
================
*/
void idTarget_Give::Spawn( void ) {
	// [EN] Auto-activate at spawn requested? / [RU] Запрошена автоактивация при спавне?
	if ( spawnArgs.GetBool( "onSpawn" ) ) {
		// [EN] Schedule activation in 50 ms. / [RU] Запланировать активацию через 50 мс.
		PostEventMS( &EV_Activate, 50 );
	}
}

/*
================
idTarget_Give::Event_Activate
================
*/
/*
================
[EN] idTarget_Give::Event_Activate: gives items to the single-player local
     player. If spawnarg "development" is set and cvar developer == 0, returns
     (dev-only give). Otherwise takes local player and scans all spawnargs with
     prefix "item": for each, looks up entityDef by value, copies dict to temp,
     assigns unique name "givenitem_<giveNum++>", spawns entity, and if it is an
     idItem calls GiveToPlayer(local player). Gives pickups/weapons/ammo/PDA
     without placing item entities in map.
[RU] idTarget_Give::Event_Activate: выдаёт предметы локальному игроку. Если
     задан spawnarg "development" и cvar developer == 0 — выход (выдача только
     для разработки). Иначе перебирает spawnargs с префиксом "item": ищет
     entityDef по значению, копирует словарь, даёт уникальное имя
     "givenitem_<giveNum++>", спавнит сущность и, если это idItem, вызывает
     GiveToPlayer(локальный игрок). Выдаёт предметы/оружие/патроны/КПК без
     размещения на карте.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_Give::Event_Activate( idEntity *activator ) {

	// [EN] Development-only give and developer mode disabled? / [RU] Выдача только для разработки и developer выключен?
	if ( spawnArgs.GetBool( "development" ) && developer.GetInteger() == 0 ) {
		// [EN] Skip giving. / [RU] Пропустить выдачу.
		return;
	}

	// [EN] Static counter ensuring unique generated item names across activations. / [RU] Статический счётчик для уникальных имён выданных предметов.
	static int giveNum = 0;
	// [EN] Local player receiving the items. / [RU] Локальный игрок-получатель.
	idPlayer *player = gameLocal.GetLocalPlayer();
	// [EN] Player exists? / [RU] Игрок существует?
	if ( player ) {
		// [EN] First spawnarg with prefix "item". / [RU] Первый spawnarg с префиксом item.
		const idKeyValue *kv = spawnArgs.MatchPrefix( "item", NULL );
		// [EN] Iterate all item* spawnargs. / [RU] Обойти все spawnargs item*.
		while ( kv ) {
			// [EN] Look up entityDef dictionary by item value (no error if missing). / [RU] Найти словарь entityDef по значению item (без ошибки при отсутствии).
			const idDict *dict = gameLocal.FindEntityDefDict( kv->GetValue(), false );
			// [EN] EntityDef found? / [RU] EntityDef найден?
			if ( dict ) {
				// [EN] Local temporary copy of item entityDef dict. / [RU] Локальная копия словаря entityDef предмета.
				idDict d2;
				// [EN] Copy entityDef key/values. / [RU] Скопировать ключи/значения entityDef.
				d2.Copy( *dict );
				// [EN] Assign unique name generated from giveNum counter. / [RU] Задать уникальное имя из счётчика giveNum.
				d2.Set( "name", va( "givenitem_%i", giveNum++ ) );
				// [EN] Local spawned item entity pointer (initialized NULL). / [RU] Локальный указатель созданной сущности предмета (изначально NULL).
				idEntity *ent = NULL;
				// [EN] Spawn entity from modified dict and verify it is idItem. / [RU] Создать сущность из изменённого словаря и проверить, что это idItem.
				if ( gameLocal.SpawnEntityDef( d2, &ent ) && ent && ent->IsType( idItem::Type ) ) {
					// [EN] Cast spawned entity to item. / [RU] Привести созданную сущность к предмету.
					idItem *item = static_cast<idItem*>(ent);
					// [EN] Give item effects to local player (inventory/health/ammo/PDA). / [RU] Выдать эффект предмета локальному игроку (инвентарь/здоровье/патроны/КПК).
					item->GiveToPlayer( gameLocal.GetLocalPlayer() );
				}
			}
			// [EN] Move to next item* spawnarg. / [RU] Перейти к следующему spawnarg item*.
			kv = spawnArgs.MatchPrefix( "item", kv );
		}
	}
}

/*
===============================================================================

idTarget_GiveEmail

===============================================================================
*/

// [EN] Register idTarget_GiveEmail class (gives PDA email or PDA-needed tip). / [RU] Регистрация класса idTarget_GiveEmail (выдаёт письмо КПК или подсказку).
CLASS_DECLARATION( idTarget, idTarget_GiveEmail )
// [EN] Bind EV_Activate to idTarget_GiveEmail::Event_Activate. / [RU] Привязать EV_Activate к idTarget_GiveEmail::Event_Activate.
EVENT( EV_Activate,				idTarget_GiveEmail::Event_Activate )
// [EN] End idTarget_GiveEmail class declaration. / [RU] Конец объявления класса idTarget_GiveEmail.
END_CLASS

/*
================
idTarget_GiveEmail::Spawn
================
*/
/*
================
[EN] idTarget_GiveEmail::Spawn: empty override in stock code; email target
     needs no spawn-time setup beyond inherited entity spawn. Kept for class
     interface compatibility.
[RU] idTarget_GiveEmail::Spawn: пустое переопределение в оригинале; цели
     письма не нужна настройка при спавне кроме унаследованного спавна сущности.
     Оставлено для совместимости интерфейса класса.
================
*/
void idTarget_GiveEmail::Spawn( void ) {
}

/*
================
idTarget_GiveEmail::Event_Activate
================
*/
/*
================
[EN] idTarget_GiveEmail::Event_Activate: gets local player and their PDA
     (idDeclPDA). If player has a PDA, calls GiveEmail(spawnarg "email"); else
     shows a HUD tip using spawnarg titles "text_infoTitle" and
     "text_PDANeeded" (with pause flag true). Gives story emails/audio logs or
     explains that the PDA is required.
[RU] idTarget_GiveEmail::Event_Activate: получает локального игрока и его КПК
     (idDeclPDA). Если КПК есть — вызывает GiveEmail(spawnarg "email"), иначе
     показывает подсказку HUD с "text_infoTitle" и "text_PDANeeded" (пауза
     true). Выдаёт сюжетные письма/аудиологи или поясняет необходимость КПК.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_GiveEmail::Event_Activate( idEntity *activator ) {
	// [EN] Get single-player local player. / [RU] Получить локального игрока.
	idPlayer *player = gameLocal.GetLocalPlayer();
	// [EN] Get player's PDA declaration. / [RU] Получить декларацию КПК игрока.
	const idDeclPDA *pda = player->GetPDA();
	// [EN] Player already owns PDA? / [RU] У игрока уже есть КПК?
	if ( pda ) {
		// [EN] Give email named by spawnarg email. / [RU] Выдать письмо из spawnarg email.
		player->GiveEmail( spawnArgs.GetString( "email" ) );
	// [EN] No PDA yet. / [RU] КПК ещё нет.
	} else {
		// [EN] Show tip explaining PDA requirement with title/text spawnargs. / [RU] Показать подсказку о необходимости КПК с заголовком/текстом.
		player->ShowTip( spawnArgs.GetString( "text_infoTitle" ), spawnArgs.GetString( "text_PDANeeded" ), true );
	}
}


/*
===============================================================================

idTarget_SetModel

===============================================================================
*/

// [EN] Register idTarget_SetModel class (changes target entities' models). / [RU] Регистрация класса idTarget_SetModel (меняет модели целей).
CLASS_DECLARATION( idTarget, idTarget_SetModel )
	// [EN] Bind EV_Activate to idTarget_SetModel::Event_Activate. / [RU] Привязать EV_Activate к idTarget_SetModel::Event_Activate.
	EVENT( EV_Activate,	idTarget_SetModel::Event_Activate )
// [EN] End idTarget_SetModel class declaration. / [RU] Конец объявления класса idTarget_SetModel.
END_CLASS

/*
================
idTarget_SetModel::Spawn
================
*/
/*
================
[EN] idTarget_SetModel::Spawn: precaches spawnarg "newmodel" so it is
     available when later activated. If the string is not a DECL_MODELDEF,
     loads it as render model via renderModelManager->FindModel(model) and as
     collision .cm via collisionModelManager->LoadModel(model, true).
     Prevents hitch/missing model when the target swaps models at runtime.
[RU] idTarget_SetModel::Spawn: предзагружает spawnarg "newmodel", чтобы модель
     была доступна при активации. Если строка не DECL_MODELDEF, загружает её как
     модель рендера через renderModelManager->FindModel(model) и как .cm модель
     столкновений через collisionModelManager->LoadModel(model, true). Избегает
     подвисаний/отсутствия модели при смене модели во время игры.
================
*/
void idTarget_SetModel::Spawn( void ) {
	// [EN] Local spawnarg model name pointer. / [RU] Локальный указатель имени модели из spawnarg.
	const char *model;

	// [EN] Read newmodel spawnarg. / [RU] Прочитать spawnarg newmodel.
	model = spawnArgs.GetString( "newmodel" );
	// [EN] Is newmodel not registered as a modelDef declaration? / [RU] newmodel не зарегистрирован как декларация modelDef?
	if ( declManager->FindType( DECL_MODELDEF, model, false ) == NULL ) {
		// [EN] Existing comment translated: precache the render model. / [RU] Перевод комментария: предзагрузить модель рендера.
		// precache the render model
		// [EN] Load render model into model manager cache. / [RU] Загрузить модель рендера в кэш менеджера моделей.
		renderModelManager->FindModel( model );
		// [EN] Existing comment translated: precache .cm files only. / [RU] Перевод комментария: предзагрузить только .cm-файлы.
		// precache .cm files only
		// [EN] Load collision model (true = .cm only/precache mode). / [RU] Загрузить модель столкновений (true — только .cm/предзагрузка).
		collisionModelManager->LoadModel( model, true );
	}
}

/*
================
idTarget_SetModel::Event_Activate
================
*/
/*
================
[EN] idTarget_SetModel::Event_Activate: for each valid target entity calls
     ent->SetModel(spawnarg "newmodel"), replacing its visual/collision model.
     Used for scripted transformations, broken/open replacements, swapping
     props/doors after events.
[RU] idTarget_SetModel::Event_Activate: каждой существующей цели вызывает
     ent->SetModel(spawnarg "newmodel"), заменяя визуальную/столкновительную
     модель. Используется для скриптовых превращений, замены сломанных/
     открытых объектов, смены пропов/дверей после событий.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_SetModel::Event_Activate( idEntity *activator ) {
	// [EN] Loop through all targets. / [RU] Цикл по всем целям.
	for( int i = 0; i < targets.Num(); i++ ) {
		// [EN] Resolve target entity into local pointer. / [RU] Получить сущность цели в локальный указатель.
		idEntity *ent = targets[ i ].GetEntity();
		// [EN] Target exists? / [RU] Цель существует?
		if ( ent ) {
			// [EN] Replace target model with newmodel spawnarg. / [RU] Заменить модель цели на spawnarg newmodel.
			ent->SetModel( spawnArgs.GetString( "newmodel" ) );
		}
	}
}


/*
===============================================================================

idTarget_SetInfluence

===============================================================================
*/

// [EN] Event EV_RestoreInfluence: restores demonic influence (note original event name typo "RestoreInfluece"). / [RU] Событие EV_RestoreInfluence: снимает демоническое влияние (в оригинале опечатка в имени "RestoreInfluece").
const idEventDef EV_RestoreInfluence( "<RestoreInfluece>" );
// [EN] Event EV_GatherEntities: gathers nearby/target entities for influence effect. / [RU] Событие EV_GatherEntities: собирает сущности для эффекта влияния.
const idEventDef EV_GatherEntities( "<GatherEntities>" );
// [EN] Event EV_Flash: white screen flash event (float duration, int out flag). / [RU] Событие EV_Flash: белая вспышка экрана (float длительность, int out).
const idEventDef EV_Flash( "<Flash>", "fd" );
// [EN] Event EV_ClearFlash: clears screen flash after duration (float). / [RU] Событие EV_ClearFlash: снимает вспышку экрана (float).
const idEventDef EV_ClearFlash( "<ClearFlash>", "f" );

// [EN] Register idTarget_SetInfluence class (demonic influence apply/restore). / [RU] Регистрация класса idTarget_SetInfluence (наложение/снятие демонического влияния).
CLASS_DECLARATION( idTarget, idTarget_SetInfluence )
	// [EN] Bind EV_Activate to apply/toggle influence. / [RU] Привязать EV_Activate к наложению/переключению влияния.
	EVENT( EV_Activate,	idTarget_SetInfluence::Event_Activate )
	// [EN] Bind EV_RestoreInfluence to restore handler. / [RU] Привязать EV_RestoreInfluence к обработчику восстановления.
	EVENT( EV_RestoreInfluence,	idTarget_SetInfluence::Event_RestoreInfluence )
	// [EN] Bind EV_GatherEntities to entity gathering handler. / [RU] Привязать EV_GatherEntities к сбору сущностей.
	EVENT( EV_GatherEntities, idTarget_SetInfluence::Event_GatherEntities )
	// [EN] Bind EV_Flash to flash handler. / [RU] Привязать EV_Flash к обработчику вспышки.
	EVENT( EV_Flash, idTarget_SetInfluence::Event_Flash )
	// [EN] Bind EV_ClearFlash to clear-flash handler. / [RU] Привязать EV_ClearFlash к обработчику снятия вспышки.
	EVENT( EV_ClearFlash, idTarget_SetInfluence::Event_ClearFlash )
// [EN] End idTarget_SetInfluence class declaration. / [RU] Конец объявления класса idTarget_SetInfluence.
END_CLASS

/*
================
idTarget_SetInfluence::idTarget_SetInfluence
================
*/
/*
================
[EN] idTarget_SetInfluence::idTarget_SetInfluence: constructor initializes
     flashIn=0, flashOut=0, delay=0, switchToCamera=NULL, soundFaded=false and
     restoreOnTrigger=false. Spawn later reloads tunables from spawnArgs.
[RU] idTarget_SetInfluence::idTarget_SetInfluence: конструктор задаёт
     flashIn=0, flashOut=0, delay=0, switchToCamera=NULL, soundFaded=false и
     restoreOnTrigger=false. Spawn позже перечитывает параметры из spawnArgs.
================
*/
idTarget_SetInfluence::idTarget_SetInfluence( void ) {
	// [EN] Zero in-flash duration. / [RU] Обнулить длительность вспышки входа.
	flashIn = 0.0f;
	// [EN] Zero out-flash duration. / [RU] Обнулить длительность вспышки выхода.
	flashOut = 0.0f;
	// [EN] Zero activation delay. / [RU] Обнулить задержку активации.
	delay = 0.0f;
	// [EN] No camera switch target initially. / [RU] Изначально нет цели переключения камеры.
	switchToCamera = NULL;
	// [EN] World sound not faded yet. / [RU] Звук мира ещё не приглушён.
	soundFaded = false;
	// [EN] Trigger does not restore on first press. / [RU] Триггер не снимает влияние при первом нажатии.
	restoreOnTrigger = false;
}

/*
================
idTarget_SetInfluence::Save
================
*/
/*
================
[EN] idTarget_SetInfluence::Save: writes all runtime state for saving/loading:
     counts and entity indices of lightList, guiList, soundList, genericList;
     flashIn/flashOut/delay floats; flashInSound/flashOutSound strings;
     switchToCamera object pointer; fovSetting start time, duration, start and
     end values; soundFaded and restoreOnTrigger booleans. Ensures mid-effect
     save preserves affected sets and timers.
[RU] idTarget_SetInfluence::Save: сохраняет всё состояние эффекта: размеры и
     номера сущностей списков lightList/guiList/soundList/genericList; float
     flashIn/flashOut/delay; строки звуков; указатель switchToCamera; поля
     fovSetting (время старта, длительность, начальное и конечное значения);
     bool soundFaded и restoreOnTrigger. Сохранение посреди эффекта сохраняет
     затронутые наборы и таймеры.
@param savefile [EN] Savegame writer / [RU] Объект записи сохранения
================
*/
void idTarget_SetInfluence::Save( idSaveGame *savefile ) const {
	// [EN] Local loop index. / [RU] Локальный индекс цикла.
	int i;

	// [EN] Write lightList count. / [RU] Записать размер lightList.
	savefile->WriteInt( lightList.Num() );
	// [EN] Loop lightList entries. / [RU] Цикл по элементам lightList.
	for( i = 0; i < lightList.Num(); i++ ) {
		// [EN] Write light entity number. / [RU] Записать номер сущности света.
		savefile->WriteInt( lightList[ i ] );
	}

	// [EN] Write guiList count. / [RU] Записать размер guiList.
	savefile->WriteInt( guiList.Num() );
	// [EN] Loop guiList entries. / [RU] Цикл по элементам guiList.
	for( i = 0; i < guiList.Num(); i++ ) {
		// [EN] Write GUI entity number. / [RU] Записать номер сущности GUI.
		savefile->WriteInt( guiList[ i ] );
	}

	// [EN] Write soundList count. / [RU] Записать размер soundList.
	savefile->WriteInt( soundList.Num() );
	// [EN] Loop soundList entries. / [RU] Цикл по элементам soundList.
	for( i = 0; i < soundList.Num(); i++ ) {
		// [EN] Write sound entity number. / [RU] Записать номер сущности звука.
		savefile->WriteInt( soundList[ i ] );
	}

	// [EN] Write genericList count. / [RU] Записать размер genericList.
	savefile->WriteInt( genericList.Num() );
	// [EN] Loop genericList entries. / [RU] Цикл по элементам genericList.
	for( i = 0; i < genericList.Num(); i++ ) {
		// [EN] Write static entity number. / [RU] Записать номер статической сущности.
		savefile->WriteInt( genericList[ i ] );
	}

	// [EN] Save in-flash duration. / [RU] Сохранить длительность вспышки входа.
	savefile->WriteFloat( flashIn );
	// [EN] Save out-flash duration. / [RU] Сохранить длительность вспышки выхода.
	savefile->WriteFloat( flashOut );

	// [EN] Save activation delay. / [RU] Сохранить задержку активации.
	savefile->WriteFloat( delay );

	// [EN] Save in-flash sound name. / [RU] Сохранить имя звука вспышки входа.
	savefile->WriteString( flashInSound );
	// [EN] Save out-flash sound name. / [RU] Сохранить имя звука вспышки выхода.
	savefile->WriteString( flashOutSound );

	// [EN] Save switchToCamera entity reference. / [RU] Сохранить ссылку на сущность switchToCamera.
	savefile->WriteObject( switchToCamera );

	// [EN] Save FOV interpolation start time. / [RU] Сохранить время старта интерполяции FOV.
	savefile->WriteFloat( fovSetting.GetStartTime() );
	// [EN] Save FOV interpolation duration. / [RU] Сохранить длительность интерполяции FOV.
	savefile->WriteFloat( fovSetting.GetDuration() );
	// [EN] Save FOV interpolation start value. / [RU] Сохранить начальное значение FOV.
	savefile->WriteFloat( fovSetting.GetStartValue() );
	// [EN] Save FOV interpolation end value. / [RU] Сохранить конечное значение FOV.
	savefile->WriteFloat( fovSetting.GetEndValue() );

	// [EN] Save whether world sound was faded. / [RU] Сохранить флаг приглушения звука мира.
	savefile->WriteBool( soundFaded );
	// [EN] Save trigger-restore toggle state. / [RU] Сохранить состояние переключателя восстановления.
	savefile->WriteBool( restoreOnTrigger );
}

/*
================
idTarget_SetInfluence::Restore
================
*/
/*
================
[EN] idTarget_SetInfluence::Restore: reads save data written by Save: four
     integer lists (light/gui/sound/generic entity numbers), flashes/delay,
     sound names, switchToCamera object reference, four fovSetting fields via
     temp set, soundFaded and restoreOnTrigger. Rebuilds affected entity sets
     so post-load restore/think behaves identically.
[RU] idTarget_SetInfluence::Restore: читает записанные Save четыре списка
     номеров сущностей, flash/delay, имена звуков, ссылку switchToCamera, четыре
     поля fovSetting через временную set, soundFaded и restoreOnTrigger.
     Восстанавливает наборы затронутых сущностей, чтобы Think/восстановление после
     загрузки работали так же.
@param savefile [EN] Savegame reader / [RU] Объект чтения сохранения
================
*/
void idTarget_SetInfluence::Restore( idRestoreGame *savefile ) {
	// [EN] Locals: loop index and item count. / [RU] Локальные: индекс цикла и количество.
	int i, num;
	// [EN] Local read entity number. / [RU] Локальный прочитанный номер сущности.
	int itemNum;
	// [EN] Local temp float for fovSetting fields. / [RU] Локальный временный float для полей fovSetting.
	float set;

	// [EN] Read lightList count. / [RU] Прочитать размер lightList.
	savefile->ReadInt( num );
	// [EN] Loop lightList entries. / [RU] Цикл по элементам lightList.
	for( i = 0; i < num; i++ ) {
		// [EN] Read light entity number. / [RU] Прочитать номер сущности света.
		savefile->ReadInt( itemNum );
		// [EN] Append to lightList. / [RU] Добавить в lightList.
		lightList.Append( itemNum );
	}

	// [EN] Read guiList count. / [RU] Прочитать размер guiList.
	savefile->ReadInt( num );
	// [EN] Loop guiList entries. / [RU] Цикл по элементам guiList.
	for( i = 0; i < num; i++ ) {
		// [EN] Read GUI entity number. / [RU] Прочитать номер сущности GUI.
		savefile->ReadInt( itemNum );
		// [EN] Append to guiList. / [RU] Добавить в guiList.
		guiList.Append( itemNum );
	}

	// [EN] Read soundList count. / [RU] Прочитать размер soundList.
	savefile->ReadInt( num );
	// [EN] Loop soundList entries. / [RU] Цикл по элементам soundList.
	for( i = 0; i < num; i++ ) {
		// [EN] Read sound entity number. / [RU] Прочитать номер сущности звука.
		savefile->ReadInt( itemNum );
		// [EN] Append to soundList. / [RU] Добавить в soundList.
		soundList.Append( itemNum );
	}

	// [EN] Read genericList count. / [RU] Прочитать размер genericList.
	savefile->ReadInt( num );
	// [EN] Loop genericList entries. / [RU] Цикл по элементам genericList.
	for ( i = 0; i < num; i++ ) {
		// [EN] Read static entity number. / [RU] Прочитать номер статической сущности.
		savefile->ReadInt( itemNum );
		// [EN] Append to genericList. / [RU] Добавить в genericList.
		genericList.Append( itemNum );
	}

	// [EN] Restore in-flash duration. / [RU] Восстановить длительность вспышки входа.
	savefile->ReadFloat( flashIn );
	// [EN] Restore out-flash duration. / [RU] Восстановить длительность вспышки выхода.
	savefile->ReadFloat( flashOut );

	// [EN] Restore delay value. / [RU] Восстановить задержку.
	savefile->ReadFloat( delay );

	// [EN] Restore in-flash sound name. / [RU] Восстановить имя звука входа.
	savefile->ReadString( flashInSound );
	// [EN] Restore out-flash sound name. / [RU] Восстановить имя звука выхода.
	savefile->ReadString( flashOutSound );

	// [EN] Restore switchToCamera entity pointer via idClass reference cast. / [RU] Восстановить указатель switchToCamera через ссылку idClass.
	savefile->ReadObject( reinterpret_cast<idClass *&>( switchToCamera ) );

	// [EN] Read temp float for start time. / [RU] Прочитать временный float времени старта.
	savefile->ReadFloat( set );
	// [EN] Apply FOV start time. / [RU] Применить время старта FOV.
	fovSetting.SetStartTime( set );
	// [EN] Read temp float for duration. / [RU] Прочитать временный float длительности.
	savefile->ReadFloat( set );
	// [EN] Apply FOV duration. / [RU] Применить длительность FOV.
	fovSetting.SetDuration( set );
	// [EN] Read temp float for start value. / [RU] Прочитать временный float начального значения.
	savefile->ReadFloat( set );
	// [EN] Apply FOV start value. / [RU] Применить начальное значение FOV.
	fovSetting.SetStartValue( set );
	// [EN] Read temp float for end value. / [RU] Прочитать временный float конечного значения.
	savefile->ReadFloat( set );
	// [EN] Apply FOV end value. / [RU] Применить конечное значение FOV.
	fovSetting.SetEndValue( set );

	// [EN] Restore soundFaded flag. / [RU] Восстановить флаг soundFaded.
	savefile->ReadBool( soundFaded );
	// [EN] Restore restoreOnTrigger flag. / [RU] Восстановить флаг restoreOnTrigger.
	savefile->ReadBool( restoreOnTrigger );
}

/*
================
idTarget_SetInfluence::Spawn
================
*/
/*
================
[EN] idTarget_SetInfluence::Spawn: schedules EV_GatherEntities at 0 ms to
     collect affected nearby/target entities, reads tunables flashIn,
     flashOut, snd_flashin, snd_flashout, delay from spawnArgs, resets
     soundFaded and restoreOnTrigger to false, and marks cinematic=true so the
     target works during scripted cutscenes.
[RU] idTarget_SetInfluence::Spawn: ставит EV_GatherEntities на 0 мс для сбора
     ближайших/целевых сущностей, читает flashIn, flashOut, snd_flashin,
     snd_flashout, delay из spawnArgs, сбрасывает soundFaded и restoreOnTrigger и
     ставит cinematic=true, чтобы target работал в скриптовых кат-сценах.
================
*/
void idTarget_SetInfluence::Spawn() {
	// [EN] Gather affected entities immediately (next event service). / [RU] Собрать затронутые сущности сразу (на следующей обработке событий).
	PostEventMS( &EV_GatherEntities, 0 );
	// [EN] Read flashIn duration (default 0). / [RU] Прочитать flashIn (по умолчанию 0).
	flashIn = spawnArgs.GetFloat( "flashIn", "0" );
	// [EN] Read flashOut duration (default 0). / [RU] Прочитать flashOut (по умолчанию 0).
	flashOut = spawnArgs.GetFloat( "flashOut", "0" );
	// [EN] Read in-flash sound shader name. / [RU] Прочитать имя звука вспышки входа.
	flashInSound = spawnArgs.GetString( "snd_flashin" );
	// [EN] Read out-flash sound shader name. / [RU] Прочитать имя звука вспышки выхода.
	flashOutSound = spawnArgs.GetString( "snd_flashout" );
	// [EN] Read activation delay in seconds (default 0). / [RU] Прочитать задержку активации в секундах (по умолчанию 0).
	delay = spawnArgs.GetFloat( "delay" );
	// [EN] Reset world-sound faded flag. / [RU] Сбросить флаг приглушения звука мира.
	soundFaded = false;
	// [EN] Reset trigger-restore state. / [RU] Сбросить состояние восстановления по триггеру.
	restoreOnTrigger = false;

	// [EN] Existing comment translated: always allow during cinematics. / [RU] Перевод комментария: разрешить всегда, в том числе в кат-сценах.
	// always allow during cinematics
	// [EN] Treat as cinematic-capable entity. / [RU] Считать сущностью, работающей в кат-сценах.
	cinematic = true;
}

/*
================
idTarget_SetInfluence::Event_Flash
================
*/
/*
================
[EN] idTarget_SetInfluence::Event_Flash: fades local player's view to white
     via player->playerView.Fade(idVec4(1,1,1,1), flash seconds). Picks sound:
     if out==0 and flashInSound non-empty plays flashInSound on
     SND_CHANNEL_VOICE; if out!=0 and either flashOutSound or flashInSound
     non-empty plays flashOutSound (or flashInSound fallback). Then posts
     EV_ClearFlash with same duration and arg flash to fade back.
[RU] idTarget_SetInfluence::Event_Flash: закрашивает вид локального игрока в
     белый через playerView.Fade(idVec4(1,1,1,1), flash секунд). Звук: при out==0
     и непустом flashInSound играет flashInSound на SND_CHANNEL_VOICE; при
     out!=0 и наличии flashOutSound/flashInSound играет flashOutSound (или
     запасной flashInSound). Затем ставит EV_ClearFlash с той же длительностью
     и аргументом flash для обратного fade.
@param flash [EN] Flash fade duration in seconds / [RU] Длительность вспышки в секундах
@param out [EN] 0 for fade-in, nonzero for fade-out / [RU] 0 — вход, ненулевое — выход
================
*/
void idTarget_SetInfluence::Event_Flash( float flash, int out ) {
	// [EN] Get local player. / [RU] Получить локального игрока.
	idPlayer *player = gameLocal.GetLocalPlayer();
	// [EN] Fade player view to opaque white over flash seconds. / [RU] Сделать вид игрока белым за flash секунд.
	player->playerView.Fade( idVec4( 1, 1, 1, 1 ), flash );
	// [EN] Local resolved sound shader pointer (initially NULL). / [RU] Локальный указатель звукового шейдера (изначально NULL).
	const idSoundShader *shader = NULL;
	// [EN] Fade-in flash with configured in-sound? / [RU] Вспышка входа с заданным звуком?
	if ( !out && flashInSound.Length() ){
		// [EN] Resolve in-flash sound shader declaration. / [RU] Найти декларацию звука вспышки входа.
		shader = declManager->FindSound( flashInSound );
		// [EN] Play in-flash sound on voice channel. / [RU] Проиграть звук вспышки входа на голосовом канале.
		player->StartSoundShader( shader, SND_CHANNEL_VOICE, 0, false, NULL );
	// [EN] Fade-out flash with out or fallback in sound? / [RU] Вспышка выхода со звуком выхода или запасным входным?
	} else if ( out && ( flashOutSound.Length() || flashInSound.Length() ) ) {
		// [EN] Resolve out sound or fallback to in sound. / [RU] Найти звук выхода или запасной входной.
		shader = declManager->FindSound( flashOutSound.Length() ? flashOutSound : flashInSound );
		// [EN] Play flash-out sound on voice channel. / [RU] Проиграть звук вспышки выхода на голосовом канале.
		player->StartSoundShader( shader, SND_CHANNEL_VOICE, 0, false, NULL );
	}
	// [EN] Schedule EV_ClearFlash after flash seconds with same duration. / [RU] Запланировать EV_ClearFlash через flash секунд с той же длительностью.
	PostEventSec( &EV_ClearFlash, flash, flash );
}


/*
================
idTarget_SetInfluence::Event_ClearFlash
================
*/
/*
================
[EN] idTarget_SetInfluence::Event_ClearFlash: fades the local player's view
     back to transparent (vec4_zero) over flash seconds, undoing Event_Flash.
[RU] idTarget_SetInfluence::Event_ClearFlash: возвращает вид локального игрока
     к прозрачному (vec4_zero) за flash секунд, отменяя Event_Flash.
@param flash [EN] Fade-out duration in seconds / [RU] Длительность снятия вспышки в секундах
================
*/
void idTarget_SetInfluence::Event_ClearFlash( float flash ) {
	// [EN] Get local player. / [RU] Получить локального игрока.
	idPlayer *player = gameLocal.GetLocalPlayer();
	// [EN] Fade view overlay back to zero alpha over flash seconds. / [RU] Убрать вспышку вида до нулевой альфы за flash секунд.
	player->playerView.Fade( vec4_zero , flash );
}
/*
================
idTarget_SetInfluence::Event_GatherEntities
================
*/
/*
================
[EN] idTarget_SetInfluence::Event_GatherEntities: collects all entities that
     will be affected by the demonic influence. Reads mode flags from
     spawnArgs: effect_demonic (stored in demonicOnly but not used later in
     stock code), effect_lights, effect_sounds, effect_guis, effect_models
     (models set but unused in scan), effect_vision, targetsOnly; effect_all
     forces lights/sounds/guis/models/vision true. Clears lightList, guiList,
     soundList (note genericList is NOT cleared here). Source entity list is
     either this target's targets (targetsOnly) or all entities within "radius"
     of this entity's physics origin via EntitiesWithinRadius. Scans list:
     idLight with spawnarg color_demonic -> lightList; idSound with snd_demonic
     -> soundList; any render entity with gui[0] and spawnarg gui_demonic ->
     guiList; idStaticEntity with color_demonic -> genericList (regardless of
     lights/guis flags). Finally resolves switchToCamera from spawnarg
     "switchToView" (FindEntity or NULL).
[RU] idTarget_SetInfluence::Event_GatherEntities: собирает сущности для
     демонического влияния. Читает флаги spawnArgs: effect_demonic (пишется в
     demonicOnly, но далее в оригинале не используется), effect_lights,
     effect_sounds, effect_guis, effect_models (models задаётся, но в скане не
     используется), effect_vision, targetsOnly; effect_all включает
     lights/sounds/guis/models/vision. Очищает lightList, guiList, soundList
     (genericList здесь НЕ очищается). Источник списка — цели target
     (targetsOnly) или все сущности в радиусе "radius" от origin физики через
     EntitiesWithinRadius. При скане: idLight с color_demonic -> lightList;
     idSound с snd_demonic -> soundList; сущность с gui[0] и gui_demonic ->
     guiList; idStaticEntity с color_demonic -> genericList (независимо от
     флагов lights/guis). В конце ищет switchToCamera по spawnarg
     "switchToView" (FindEntity или NULL).
================
*/
void idTarget_SetInfluence::Event_GatherEntities() {
	// [EN] Locals: loop index and number of scanned entities. / [RU] Локальные: индекс цикла и число сканируемых сущностей.
	int i, listedEntities;
	// [EN] Local fixed array of candidate entity pointers. / [RU] Локальный фиксированный массив указателей сущностей.
	idEntity *entityList[ MAX_GENTITIES ];

	// [EN] Mode flag effect_demonic (stock quirk: read but unused later). / [RU] Флаг effect_demonic (в оригинале читается, но далее не используется).
	bool demonicOnly = spawnArgs.GetBool( "effect_demonic" );
	// [EN] Mode flag: affect lights. / [RU] Флаг режима: затрагивать свет.
	bool lights = spawnArgs.GetBool( "effect_lights" );
	// [EN] Mode flag: affect sounds. / [RU] Флаг режима: затрагивать звуки.
	bool sounds = spawnArgs.GetBool( "effect_sounds" );
	// [EN] Mode flag: affect GUIs. / [RU] Флаг режима: затрагивать GUI.
	bool guis = spawnArgs.GetBool( "effect_guis" );
	// [EN] Mode flag effect_models (set here, used only in effect_all below). / [RU] Флаг effect_models (задаётся здесь, используется только в effect_all ниже).
	bool models = spawnArgs.GetBool( "effect_models" );
	// [EN] Mode flag: affect player vision/screen. / [RU] Флаг режима: затрагивать зрение/экран игрока.
	bool vision = spawnArgs.GetBool( "effect_vision" );
	// [EN] Mode flag: gather only target list instead of radius search. / [RU] Флаг режима: брать только список целей вместо поиска по радиусу.
	bool targetsOnly = spawnArgs.GetBool( "targetsOnly" );

	// [EN] Clear gathered light list. / [RU] Очистить список света.
	lightList.Clear();
	// [EN] Clear gathered GUI list. / [RU] Очистить список GUI.
	guiList.Clear();
	// [EN] Clear gathered sound list. / [RU] Очистить список звука.
	soundList.Clear();

	// [EN] effect_all shortcut enabled? / [RU] Включён режим effect_all?
	if ( spawnArgs.GetBool( "effect_all" ) ) {
		// [EN] Force all effect category flags on. / [RU] Включить все категории эффектов.
		lights = sounds = guis = models = vision = true;
	}

	// [EN] Gather only explicitly listed targets? / [RU] Собирать только явно указанные цели?
	if ( targetsOnly ) {
		// [EN] Number of target references. / [RU] Число ссылок на цели.
		listedEntities = targets.Num();
		// [EN] Copy every target pointer into scan array. / [RU] Скопировать указатели целей в массив сканирования.
		for ( i = 0; i < listedEntities; i++ ) {
			// [EN] Store target entity pointer. / [RU] Сохранить указатель цели.
			entityList[i] = targets[i].GetEntity();
		}
	// [EN] Radius search mode. / [RU] Режим поиска по радиусу.
	} else {
		// [EN] Read effect radius from spawnArgs. / [RU] Прочитать радиус эффекта из spawnArgs.
		float radius = spawnArgs.GetFloat( "radius" );
		// [EN] Find all entities within radius of target's origin. / [RU] Найти все сущности в радиусе от origin target.
		listedEntities = gameLocal.EntitiesWithinRadius( GetPhysics()->GetOrigin(), radius, entityList, MAX_GENTITIES );
	}

	// [EN] Scan gathered entity array. / [RU] Пройти массив найденных сущностей.
	for( i = 0; i < listedEntities; i++ ) {
		// [EN] Candidate entity pointer. / [RU] Указатель сущности-кандидата.
		idEntity *ent = entityList[ i ];
		// [EN] Valid entity? / [RU] Сущность существует?
		if ( ent ) {
			// [EN] Lights enabled, entity is light and has color_demonic spawnarg? / [RU] Свет включён, сущность — свет и есть spawnarg color_demonic?
			if ( lights && ent->IsType( idLight::Type ) && ent->spawnArgs.FindKey( "color_demonic" ) ) {
				// [EN] Record light entity number. / [RU] Запомнить номер сущности света.
				lightList.Append( ent->entityNumber );
				// [EN] Already classified as light; next entity. / [RU] Уже классифицирован как свет; следующая.
				continue;
			}
			// [EN] Sounds enabled, entity is sound and has snd_demonic? / [RU] Звук включён, сущность — звук и есть snd_demonic?
			if ( sounds && ent->IsType( idSound::Type ) && ent->spawnArgs.FindKey( "snd_demonic" ) ) {
				// [EN] Record sound entity number. / [RU] Запомнить номер сущности звука.
				soundList.Append( ent->entityNumber );
				// [EN] Next entity. / [RU] Следующая сущность.
				continue;
			}
			// [EN] GUIs enabled, entity has render entity/GUI0 and gui_demonic? / [RU] GUI включён, есть render entity/GUI0 и gui_demonic?
			if ( guis && ent->GetRenderEntity() && ent->GetRenderEntity()->gui[ 0 ] && ent->spawnArgs.FindKey( "gui_demonic" ) ) {
				// [EN] Record GUI entity number. / [RU] Запомнить номер сущности GUI.
				guiList.Append( ent->entityNumber );
				// [EN] Next entity. / [RU] Следующая сущность.
				continue;
			}
			// [EN] Static entity with color_demonic? (note: checked even if lights/guis flags false) / [RU] Статическая сущность с color_demonic? (проверяется даже при выключенных lights/guis)
			if ( ent->IsType( idStaticEntity::Type ) && ent->spawnArgs.FindKey( "color_demonic" ) ) {
				// [EN] Record generic static entity number. / [RU] Запомнить номер статической сущности.
				genericList.Append( ent->entityNumber );
				// [EN] Next entity. / [RU] Следующая сущность.
				continue;
			}
		}
	}
	// [EN] Local temp string for camera entity name. / [RU] Локальная строка имени сущности камеры.
	idStr temp;
	// [EN] Read switchToView spawnarg. / [RU] Прочитать spawnarg switchToView.
	temp = spawnArgs.GetString( "switchToView" );
	// [EN] Resolve camera entity if name non-empty, else NULL. / [RU] Найти сущность камеры при непустом имени, иначе NULL.
	switchToCamera = ( temp.Length() ) ? gameLocal.FindEntity( temp ) : NULL;

}

/*
================
idTarget_SetInfluence::Event_Activate
================
*/
/*
================
[EN] idTarget_SetInfluence::Event_Activate: applies the demonic influence
     overhaul. Reads local player. If "triggerActivate" is set, alternates:
     when restoreOnTrigger true, processes EV_RestoreInfluence, resets flag and
     returns; else sets restoreOnTrigger true. Reads fadeWorldSounds time. If
     delay>0, re-posts EV_Activate after delay seconds, zeroes delay, starts
     world sound fade if fadeTime and returns; else if fadeTime and !soundFaded
     fades class 0 by -40 dB. Optionally ActivateTargets when "triggerTargets".
     Queues EV_Flash after 0 with flashIn (out=0), posts EV_StartSoundShader for
     snd_influence after flashIn, activates switchToCamera after flashIn+0.05,
     starts FOV interpolation if "fov" nonzero and enables TH_THINK. Applies
     demonic changes: static entities fade to color_demonic, lights switch
     material to mat_demonic and fade to color_demonic (fallback _color), sounds
     either overlay snd_demonic on SND_CHANNEL_DEMONIC or stop and set main
     sound, GUIs replace present slots with gui_demonic[N] and refresh visuals.
     Sets player's influence level, optional snapAngle view/body angles, optional
     influence view mtrVision/skinVision/visionRadius, game-wide global material
     mtrWorld, and unless restoreOnTrigger schedules EV_RestoreInfluence after
     "time" seconds. Drives the Hell/evil transformation sequences, menus/HUD
     distortion, demonic ambience and player FOV/vision effects.
[RU] idTarget_SetInfluence::Event_Activate: накладывает демоническое влияние.
     Берёт локального игрока. При "triggerActivate" чередует: если
     restoreOnTrigger — вызывает EV_RestoreInfluence, сбрасывает флаг и выходит;
     иначе ставит restoreOnTrigger=true. Читает fadeWorldSounds. При delay>0
     перезапускает EV_Activate через delay секунд, обнуляет delay, запускает
     приглушение звука мира при fadeTime и выходит; иначе при fadeTime и
     !soundFaded приглушает класс 0 на -40 дБ. Опционально ActivateTargets при
     "triggerTargets". Ставит EV_Flash через 0 с flashIn (out=0),
     EV_StartSoundShader snd_influence через flashIn, активацию switchToCamera
     через flashIn+0.05, запускает интерполяцию FOV при ненулевом "fov" и
     включает TH_THINK. Применяет демонические изменения: статика плавно меняет
     цвет на color_demonic, свет ставит материал mat_demonic и цвет
     color_demonic (запасной _color), звук либо накладывает snd_demonic на
     SND_CHANNEL_DEMONIC, либо останавливает и меняет основной звук, GUI
     заменяют имеющиеся слоты на gui_demonic[N] и обновляют визуал. Задаёт
     influenceLevel игрока, опционально snapAngle для вида и тела, опционально
     influence view (mtrVision/skinVision/visionRadius), глобальный материал
     mtrWorld; при !restoreOnTrigger планирует EV_RestoreInfluence через "time"
     секунд. Управляет адскими превращениями, искажением HUD, демоническим
     эмбиентом и FOV/зрением игрока.
@param activator [EN] Entity that activated this target / [RU] Сущность, активировавшая target
================
*/
void idTarget_SetInfluence::Event_Activate( idEntity *activator ) {
	// [EN] Locals: outer/inner loop indices. / [RU] Локальные: индексы внешнего/внутреннего циклов.
	int i, j;
	// [EN] Local resolved entity pointer. / [RU] Локальный указатель сущности.
	idEntity *ent;
	// [EN] Local light entity pointer. / [RU] Локальный указатель света.
	idLight *light;
	// [EN] Local sound entity pointer. / [RU] Локальный указатель звука.
	idSound *sound;
	// [EN] Local static entity pointer. / [RU] Локальный указатель статической сущности.
	idStaticEntity *generic;
	// [EN] Local string for spawnarg values. / [RU] Локальная строка значений spawnarg.
	const char *parm;
	// [EN] Local string for vision skin name. / [RU] Локальная строка имени скина зрения.
	const char *skin;
	// [EN] Local flag whether GUI list changed. / [RU] Локальный флаг изменения GUI.
	bool update;
	// [EN] Local RGB color vector. / [RU] Локальный RGB-вектор цвета.
	idVec3 color;
	// [EN] Local RGBA target color for fades. / [RU] Локальный RGBA-цвет цели для fade.
	idVec4 colorTo;
	// [EN] Local player pointer. / [RU] Локальный указатель игрока.
	idPlayer *player;

	// [EN] Get single-player local player. / [RU] Получить локального игрока.
	player = gameLocal.GetLocalPlayer();

	// [EN] Toggle mode on each activation? / [RU] Режим переключения по активациям?
	if ( spawnArgs.GetBool( "triggerActivate" ) ) {
		// [EN] Already applied; next trigger restores? / [RU] Уже применено; следующий триггер снимает?
		if ( restoreOnTrigger ) {
			// [EN] Run restore influence logic now. / [RU] Выполнить восстановление влияния сейчас.
			ProcessEvent( &EV_RestoreInfluence );
			// [EN] Reset toggle flag after restore. / [RU] Сбросить флаг после восстановления.
			restoreOnTrigger = false;
			// [EN] Done for this activation. / [RU] Завершить эту активацию.
			return;
		}
		// [EN] Mark that influence is now applied. / [RU] Отметить, что влияние применено.
		restoreOnTrigger = true;
	}

	// [EN] Read world-sound fade time in seconds. / [RU] Прочитать время приглушения звука мира в секундах.
	float fadeTime = spawnArgs.GetFloat( "fadeWorldSounds" );

	// [EN] Start delayed by spawnarg delay? / [RU] Запуск отложен на spawnarg delay?
	if ( delay > 0.0f ) {
		// [EN] Re-post activation after delay seconds with same activator. / [RU] Перезапустить активацию через delay секунд с тем же активатором.
		PostEventSec( &EV_Activate, delay, activator );
		// [EN] One-shot delay: clear it so re-posted activation runs immediately. / [RU] Задержка одноразовая: обнулить, чтобы перезапуск выполнился сразу.
		delay = 0.0f;
		// [EN] Existing comment translated: start any sound fading now (during delay). / [RU] Перевод комментария: запустить приглушение звука сразу (во время задержки).
		// start any sound fading now
		// [EN] World fade configured? / [RU] Приглушение мира настроено?
		if ( fadeTime ) {
			// [EN] Fade sound class 0 by -40 dB over fadeTime seconds. / [RU] Приглушить класс звука 0 на -40 дБ за fadeTime секунд.
			gameSoundWorld->FadeSoundClasses( 0, -40.0f, fadeTime );
			// [EN] Remember that world sound is faded. / [RU] Запомнить, что звук мира приглушён.
			soundFaded = true;
		}
		// [EN] Return until delayed activation fires. / [RU] Выйти до срабатывания отложенной активации.
		return;
	// [EN] Immediate activation with fade configured and not yet faded? / [RU] Немедленная активация с настроенным fade и ещё не приглушённым звуком?
	} else if ( fadeTime && !soundFaded ) {
		// [EN] Fade world sound class 0 down. / [RU] Приглушить класс звука мира 0.
		gameSoundWorld->FadeSoundClasses( 0, -40.0f, fadeTime );
		// [EN] Mark world sound faded. / [RU] Отметить звук мира как приглушённый.
		soundFaded = true;
	}

	// [EN] Forward activation to own targets? / [RU] Передать активацию своим целям?
	if ( spawnArgs.GetBool( "triggerTargets" ) ) {
		// [EN] Activate target entities with same activator. / [RU] Активировать цели с тем же активатором.
		ActivateTargets( activator );
	}

	// [EN] In-flash configured? / [RU] Вспышка входа задана?
	if ( flashIn ) {
		// [EN] Queue white flash immediately (out=0) with flashIn seconds. / [RU] Поставить белую вспышку сразу (out=0) на flashIn секунд.
		PostEventSec( &EV_Flash, 0.0f, flashIn, 0 );
	}

	// [EN] Read influence sound shader name spawnarg snd_influence. / [RU] Прочитать имя звука влияния spawnarg snd_influence.
	parm = spawnArgs.GetString( "snd_influence" );
	// [EN] Non-empty sound name? / [RU] Имя звука непустое?
	if ( parm && *parm ) {
		// [EN] Play influence sound after flashIn seconds on any channel. / [RU] Проиграть звук влияния через flashIn секунд на любом канале.
		PostEventSec( &EV_StartSoundShader, flashIn, parm, SND_CHANNEL_ANY );
	}

	// [EN] Camera switch entity resolved? / [RU] Сущность переключения камеры найдена?
	if ( switchToCamera ) {
		// [EN] Activate camera target after flashIn + 0.05 seconds. / [RU] Активировать цель камеры через flashIn + 0.05 секунд.
		switchToCamera->PostEventSec( &EV_Activate, flashIn + 0.05f, this );
	}

	// [EN] Read target FOV spawnarg. / [RU] Прочитать spawnarg целевого FOV.
	int fov = spawnArgs.GetInt( "fov" );
	// [EN] FOV change requested? / [RU] Запрошено изменение FOV?
	if ( fov ) {
		// [EN] Init FOV interpolation from player's DefaultFov to fov over fovTime ms. / [RU] Запустить интерполяцию FOV от DefaultFov игрока до fov за fovTime мс.
		fovSetting.Init( gameLocal.time, SEC2MS( spawnArgs.GetFloat( "fovTime" ) ), player->DefaultFov(), fov );
		// [EN] Enable Think to animate FOV. / [RU] Включить Think для анимации FOV.
		BecomeActive( TH_THINK );
	}

	// [EN] Loop over gathered static entities. / [RU] Цикл по собранным статическим сущностям.
	for ( i = 0; i < genericList.Num(); i++ ) {
		// [EN] Resolve entity by stored number. / [RU] Найти сущность по сохранённому номеру.
		ent = gameLocal.entities[genericList[i]];
		// [EN] Entity gone? / [RU] Сущность исчезла?
		if ( ent == NULL ) {
			// [EN] Skip stale entity index. / [RU] Пропустить устаревший индекс.
			continue;
		}
		// [EN] Cast to static entity. / [RU] Привести к статической сущности.
		generic = static_cast<idStaticEntity*>( ent );
		// [EN] Read demonic color vector spawnarg. / [RU] Прочитать вектор демонического цвета.
		color = generic->spawnArgs.GetVector( "color_demonic" );
		// [EN] Build opaque RGBA target color. / [RU] Собрать непрозрачный RGBA-цвет.
		colorTo.Set( color.x, color.y, color.z, 1.0f );
		// [EN] Fade static entity to target color over fade_time (default 0.25 s). / [RU] Плавно перекрасить статику за fade_time (по умолчанию 0.25 с).
		generic->Fade( colorTo, spawnArgs.GetFloat( "fade_time", "0.25" ) );
	}

	// [EN] Loop over gathered lights. / [RU] Цикл по собранным источникам света.
	for ( i = 0; i < lightList.Num(); i++ ) {
		// [EN] Resolve light entity by stored number. / [RU] Найти свет по сохранённому номеру.
		ent = gameLocal.entities[lightList[i]];
		// [EN] Entity missing or no longer light? / [RU] Сущность отсутствует или уже не свет?
		if ( ent == NULL || !ent->IsType( idLight::Type ) ) {
			// [EN] Skip invalid light entry. / [RU] Пропустить некорректную запись света.
			continue;
		}
		// [EN] Cast entity to idLight. / [RU] Привести сущность к idLight.
		light = static_cast<idLight *>(ent);
		// [EN] Read light material override spawnarg mat_demonic. / [RU] Прочитать spawnarg материала света mat_demonic.
		parm = light->spawnArgs.GetString( "mat_demonic" );
		// [EN] Demonic light material specified? / [RU] Демонический материал света указан?
		if ( parm && *parm ) {
			// [EN] Switch light shader to demonic material. / [RU] Переключить шейдер света на демонический материал.
			light->SetShader( parm );
		}

		// [EN] Read base _color spawnarg as fallback. / [RU] Прочитать базовый _color как запасной.
		color = light->spawnArgs.GetVector( "_color" );
		// [EN] Read color_demonic with fallback to _color string. / [RU] Прочитать color_demonic с запасным вариантом _color.
		color = light->spawnArgs.GetVector( "color_demonic", color.ToString() );
		// [EN] Build opaque RGBA target color. / [RU] Собрать непрозрачный RGBA-цвет.
		colorTo.Set( color.x, color.y, color.z, 1.0f );
		// [EN] Fade light to demonic color over fade_time. / [RU] Плавно перевести свет в демонический цвет за fade_time.
		light->Fade( colorTo, spawnArgs.GetFloat( "fade_time", "0.25" ) );
	}

	// [EN] Loop over gathered sound entities. / [RU] Цикл по собранным звуковым сущностям.
	for ( i = 0; i < soundList.Num(); i++ ) {
		// [EN] Resolve sound entity by stored number. / [RU] Найти звук по сохранённому номеру.
		ent = gameLocal.entities[soundList[i]];
		// [EN] Entity missing or no longer idSound? / [RU] Сущность отсутствует или уже не idSound?
		if ( ent == NULL || !ent->IsType( idSound::Type ) ) {
			// [EN] Skip invalid sound entry. / [RU] Пропустить некорректную запись звука.
			continue;
		}
		// [EN] Cast entity to idSound. / [RU] Привести сущность к idSound.
		sound = static_cast<idSound *>(ent);
		// [EN] Read demonic sound shader spawnarg snd_demonic. / [RU] Прочитать spawnarg демонического звука snd_demonic.
		parm = sound->spawnArgs.GetString( "snd_demonic" );
		// [EN] Demonic sound configured? / [RU] Демонический звук задан?
		if ( parm && *parm ) {
			// [EN] Overlay demonic sound instead of replacing? / [RU] Наложить демонический звук вместо замены?
			if ( sound->spawnArgs.GetBool( "overlayDemonic" ) ) {
				// [EN] Start snd_demonic on dedicated demonic channel without replacing base sound. / [RU] Запустить snd_demonic на отдельном демоническом канале, не заменяя базовый звук.
				sound->StartSound( "snd_demonic", SND_CHANNEL_DEMONIC, 0, false, NULL );
			// [EN] Replace main sound. / [RU] Заменить основной звук.
			} else {
				// [EN] Stop all sound channels on entity. / [RU] Остановить все каналы звука сущности.
				sound->StopSound( SND_CHANNEL_ANY, false );
				// [EN] Set main sound shader to snd_demonic name. / [RU] Задать основной звуковой шейдер snd_demonic.
				sound->SetSound( parm );
			}
		}
	}

	// [EN] Loop over gathered GUI entities. / [RU] Цикл по собранным сущностям GUI.
	for ( i = 0; i < guiList.Num(); i++ ) {
		// [EN] Resolve entity by stored number. / [RU] Найти сущность по номеру.
		ent = gameLocal.entities[guiList[i]];
		// [EN] Entity missing or has no render entity? / [RU] Сущность отсутствует или нет render entity?
		if ( ent == NULL || ent->GetRenderEntity() == NULL ) {
			// [EN] Skip invalid GUI entry. / [RU] Пропустить некорректную запись GUI.
			continue;
		}
		// [EN] No GUI slot updated yet. / [RU] Пока ни один слот GUI не обновлён.
		update = false;
		// [EN] Loop over all render entity GUI slots. / [RU] Цикл по слотам GUI сущности рендера.
		for ( j = 0; j < MAX_RENDERENTITY_GUI; j++ ) {
			// [EN] Slot occupied and matching gui_demonic (or gui_demonicN) spawnarg exists? / [RU] Слот занят и есть spawnarg gui_demonic (или gui_demonicN)?
			if ( ent->GetRenderEntity()->gui[ j ] && ent->spawnArgs.FindKey( j == 0 ? "gui_demonic" : va( "gui_demonic%d", j+1 ) ) ) {
				// [EN] Replace GUI slot with demonic GUI declaration (unique). / [RU] Заменить слот GUI демонической декларацией GUI.
				ent->GetRenderEntity()->gui[ j ] = uiManager->FindGui( ent->spawnArgs.GetString( j == 0 ? "gui_demonic" : va( "gui_demonic%d", j+1 ) ), true );
				// [EN] Mark GUI entity as changed. / [RU] Отметить сущность GUI как изменённую.
				update = true;
			}
		}

		// [EN] Any GUI slot changed? / [RU] Хотя бы один слот GUI изменён?
		if ( update ) {
			// [EN] Refresh render entity visuals. / [RU] Обновить визуал сущности рендера.
			ent->UpdateVisuals();
			// [EN] Present render entity to render world. / [RU] Отправить сущность рендера в мир рендера.
			ent->Present();
		}
	}

	// [EN] Set player's influence HUD level from spawnarg influenceLevel. / [RU] Задать уровень влияния HUD игрока из influenceLevel.
	player->SetInfluenceLevel( spawnArgs.GetInt( "influenceLevel" ) );

	// [EN] Read optional snapAngle spawnarg. / [RU] Прочитать необязательный spawnarg snapAngle.
	int snapAngle = spawnArgs.GetInt( "snapAngle" );
	// [EN] Snap angle requested? / [RU] Задан угол фиксации?
	if ( snapAngle ) {
		// [EN] Build Euler angles with only yaw snapAngle. / [RU] Собрать углы Эйлера только с рысканием snapAngle.
		idAngles ang( 0, snapAngle, 0 );
		// [EN] Snap player camera view angles. / [RU] Зафиксировать углы обзора игрока.
		player->SetViewAngles( ang );
		// [EN] Snap player body angles. / [RU] Зафиксировать углы тела игрока.
		player->SetAngles( ang );
	}

	// [EN] Vision effect enabled? / [RU] Эффект зрения включён?
	if ( spawnArgs.GetBool( "effect_vision" ) ) {
		// [EN] Read material for vision overlay mtrVision. / [RU] Прочитать материал оверлея зрения mtrVision.
		parm = spawnArgs.GetString( "mtrVision" );
		// [EN] Read skin for vision overlay skinVision. / [RU] Прочитать скин оверлея зрения skinVision.
		skin = spawnArgs.GetString( "skinVision" );
		// [EN] Apply player influence view material/skin/radius bound to this target. / [RU] Применить материал/скин/радиус влияния на вид игрока, привязанный к target.
		player->SetInfluenceView( parm, skin, spawnArgs.GetInt( "visionRadius" ), this );
	}

	// [EN] Read world material override mtrWorld. / [RU] Прочитать переопределение материала мира mtrWorld.
	parm = spawnArgs.GetString( "mtrWorld" );
	// [EN] World material name non-empty? / [RU] Имя материала мира непустое?
	if ( parm && *parm ) {
		// [EN] Set global material on game world to named material. / [RU] Задать глобальный материал мира по имени.
		gameLocal.SetGlobalMaterial( declManager->FindMaterial( parm ) );
	}

	// [EN] Not in trigger-toggle mode (auto restore after time)? / [RU] Не режим переключения (автовосстановление через time)?
	if ( !restoreOnTrigger ) {
		// [EN] Schedule restore after "time" seconds converted to ms. / [RU] Запланировать восстановление через "time" секунд в мс.
		PostEventMS( &EV_RestoreInfluence, SEC2MS( spawnArgs.GetFloat( "time" ) ) );
	}
}

/*
================
idTarget_SetInfluence::Think
================
*/
/*
================
[EN] idTarget_SetInfluence::Think: while TH_THINK is active gets local player
     and pushes current interpolated fovSetting value at gameLocal.time into
     player->SetInfluenceFov(); when interpolation is done, resets influence FOV
     to 0 unless spawnarg "leaveFOV" is set and removes TH_THINK. If not
     thinking, clears TH_ALL. Drives smooth FOV transition during influence.
[RU] idTarget_SetInfluence::Think: пока TH_THINK активен, берёт локального
     игрока и передаёт текущее интерполированное значение fovSetting на
     gameLocal.time в player->SetInfluenceFov(); по завершении сбрасывает
     influence FOV в 0, если не задан spawnarg "leaveFOV", и снимает TH_THINK.
     Если не думает — сбрасывает TH_ALL. Плавно ведёт FOV во время влияния.
================
*/
void idTarget_SetInfluence::Think( void ) {
	// [EN] FOV Think active? / [RU] Think FOV активен?
	if ( thinkFlags & TH_THINK ) {
		// [EN] Get local player pointer. / [RU] Получить локального игрока.
		idPlayer *player = gameLocal.GetLocalPlayer();
		// [EN] Apply interpolated FOV at current time. / [RU] Применить интерполированный FOV на текущее время.
		player->SetInfluenceFov( fovSetting.GetCurrentValue( gameLocal.time ) );
		// [EN] FOV interpolation finished? / [RU] Интерполяция FOV завершена?
		if ( fovSetting.IsDone( gameLocal.time ) ) {
			// [EN] FOV should not persist after effect? / [RU] FOV не должен оставаться после эффекта?
			if ( !spawnArgs.GetBool( "leaveFOV" ) ) {
				// [EN] Reset influence FOV to zero. / [RU] Сбросить influence FOV в ноль.
				player->SetInfluenceFov( 0 );
			}
			// [EN] Stop Think. / [RU] Остановить Think.
			BecomeInactive( TH_THINK );
		}
	// [EN] Not thinking. / [RU] Не в think.
	} else {
		// [EN] Clear all think flags. / [RU] Сбросить все флаги think.
		BecomeInactive( TH_ALL );
	}
}


/*
================
idTarget_SetInfluence::Event_RestoreInfluence
================
*/
/*
================
[EN] idTarget_SetInfluence::Event_RestoreInfluence: reverts demonic influence.
     If flashOut configured queues EV_Flash immediately with out=1; if
     switchToCamera resolved posts EV_Activate to it with 0 delay. Fades every
     gathered static entity back to white (1,1,1,1), lights back to their
     "texture" material (default "lights/squarelight1") unless leave_demonic_mat
     is set and back to _color, sounds stop and restore s_shader, GUIs replace
     present slots with gui/guiN declarations and refresh visuals (stock bug:
     checks GetRenderEntity() on this target instead of ent). Then resets player
     influence level 0, clears influence view and FOV, clears global material,
     and fades world sound class 0 back to 0 dB over fadeTime/2 if fadeTime set
     (stock quirk: does not clear soundFaded flag here). Restores normal visual,
     audio and gameplay presentation after Hell sequences.
[RU] idTarget_SetInfluence::Event_RestoreInfluence: снимает демоническое
     влияние. При flashOut ставит EV_Flash сразу с out=1; если есть
     switchToCamera — шлёт ему EV_Activate с задержкой 0. Возвращает статике
     белый цвет (1,1,1,1), свету — материал "texture" (по умолчанию
     "lights/squarelight1"), если не задан leave_demonic_mat, и цвет _color,
     звукам — останавливает и возвращает s_shader, GUI — заменяет слоты на
     gui/guiN и обновляет визуал (ошибка оригинала: проверяется
     GetRenderEntity() у this, а не у ent). Затем сбрасывает influenceLevel
     игрока в 0, очищает influence view и FOV, глобальный материал и возвращает
     громкость класса звука 0 к 0 дБ за fadeTime/2 при fadeTime (особенность:
     флаг soundFaded здесь не сбрасывается). Возвращает обычный вид, звук и
     геймплей после адских сцен.
================
*/
void idTarget_SetInfluence::Event_RestoreInfluence() {
	// [EN] Locals: loop indices. / [RU] Локальные: индексы циклов.
	int i, j;
	// [EN] Local resolved entity pointer. / [RU] Локальный указатель сущности.
	idEntity *ent;
	// [EN] Local light pointer. / [RU] Локальный указатель света.
	idLight *light;
	// [EN] Local sound pointer. / [RU] Локальный указатель звука.
	idSound *sound;
	// [EN] Local static entity pointer. / [RU] Локальный указатель статической сущности.
	idStaticEntity *generic;
	// [EN] Local flag whether any GUI slot changed. / [RU] Локальный флаг изменения GUI.
	bool update;
	// [EN] Local RGB color vector. / [RU] Локальный RGB-вектор цвета.
	idVec3 color;
	// [EN] Local RGBA fade target color. / [RU] Локальный RGBA-цвет цели fade.
	idVec4 colorTo;

	// [EN] Out-flash configured? / [RU] Вспышка выхода задана?
	if ( flashOut ) {
		// [EN] Queue white flash immediately with out=1 and flashOut seconds. / [RU] Поставить белую вспышку сразу с out=1 и flashOut секунд.
		PostEventSec( &EV_Flash, 0.0f, flashOut, 1 );
	}

	// [EN] Camera switch entity exists? / [RU] Сущность переключения камеры есть?
	if ( switchToCamera ) {
		// [EN] Re-activate camera target immediately to switch view back. / [RU] Повторно активировать камеру сразу для возврата вида.
		switchToCamera->PostEventMS( &EV_Activate, 0.0f, this );
	}

	// [EN] Loop gathered static entities. / [RU] Цикл по статическим сущностям.
	for ( i = 0; i < genericList.Num(); i++ ) {
		// [EN] Resolve entity by number. / [RU] Найти сущность по номеру.
		ent = gameLocal.entities[genericList[i]];
		// [EN] Entity gone? / [RU] Сущность исчезла?
		if ( ent == NULL ) {
			// [EN] Skip stale entity. / [RU] Пропустить устаревшую сущность.
			continue;
		}
		// [EN] Cast to static entity. / [RU] Привести к статической сущности.
		generic = static_cast<idStaticEntity*>( ent );
		// [EN] Target color white opaque. / [RU] Целевой цвет — белый непрозрачный.
		colorTo.Set( 1.0f, 1.0f, 1.0f, 1.0f );
		// [EN] Fade static entity back to white over fade_time. / [RU] Плавно вернуть статике белый цвет за fade_time.
		generic->Fade( colorTo, spawnArgs.GetFloat( "fade_time", "0.25" ) );
	}

	// [EN] Loop gathered lights. / [RU] Цикл по источникам света.
	for ( i = 0; i < lightList.Num(); i++ ) {
		// [EN] Resolve light entity by number. / [RU] Найти свет по номеру.
		ent = gameLocal.entities[lightList[i]];
		// [EN] Entity missing or not idLight? / [RU] Сущность отсутствует или не idLight?
		if ( ent == NULL || !ent->IsType( idLight::Type ) ) {
			// [EN] Skip invalid light. / [RU] Пропустить некорректный свет.
			continue;
		}
		// [EN] Cast to idLight. / [RU] Привести к idLight.
		light = static_cast<idLight *>(ent);
		// [EN] Should original light material NOT be restored? / [RU] Не восстанавливать исходный материал света?
		if ( !light->spawnArgs.GetBool( "leave_demonic_mat" ) ) {
			// [EN] Read normal light material name texture (default squarelight1). / [RU] Прочитать обычный материал света texture (по умолчанию squarelight1).
			const char *texture = light->spawnArgs.GetString( "texture", "lights/squarelight1" );
			// [EN] Restore light shader material. / [RU] Восстановить материал шейдера света.
			light->SetShader( texture );
		}
		// [EN] Read normal light color _color. / [RU] Прочитать обычный цвет света _color.
		color = light->spawnArgs.GetVector( "_color" );
		// [EN] Build opaque RGBA color. / [RU] Собрать непрозрачный RGBA-цвет.
		colorTo.Set( color.x, color.y, color.z, 1.0f );
		// [EN] Fade light back to original color. / [RU] Плавно вернуть свету исходный цвет.
		light->Fade( colorTo, spawnArgs.GetFloat( "fade_time", "0.25" ) );
	}

	// [EN] Loop gathered sounds. / [RU] Цикл по звуковым сущностям.
	for ( i = 0; i < soundList.Num(); i++ ) {
		// [EN] Resolve sound entity by number. / [RU] Найти звук по номеру.
		ent = gameLocal.entities[soundList[i]];
		// [EN] Entity missing or not idSound? / [RU] Сущность отсутствует или не idSound?
		if ( ent == NULL || !ent->IsType( idSound::Type ) ) {
			// [EN] Skip invalid sound. / [RU] Пропустить некорректный звук.
			continue;
		}
		// [EN] Cast to idSound. / [RU] Привести к idSound.
		sound = static_cast<idSound *>(ent);
		// [EN] Stop all channels (including demonic overlay/replaced sound). / [RU] Остановить все каналы (включая демонический оверлей/замену).
		sound->StopSound( SND_CHANNEL_ANY, false );
		// [EN] Restore original sound shader from spawnarg s_shader. / [RU] Восстановить исходный звук из spawnarg s_shader.
		sound->SetSound( sound->spawnArgs.GetString( "s_shader" ) );
	}

	// [EN] Loop gathered GUI entities. / [RU] Цикл по сущностям GUI.
	for ( i = 0; i < guiList.Num(); i++ ) {
		// [EN] Resolve entity by number. / [RU] Найти сущность по номеру.
		ent = gameLocal.entities[guiList[i]];
		// [EN] Entity missing or render entity NULL? (original checks this->GetRenderEntity instead of ent's — stock bug). / [RU] Сущность отсутствует или render entity NULL? (оригинал проверяет this->GetRenderEntity вместо ent — ошибка оригинала).
		if ( ent == NULL || GetRenderEntity() == NULL ) {
			// [EN] Skip invalid GUI entity. / [RU] Пропустить некорректную сущность GUI.
			continue;
		}
		// [EN] No GUI slot updated yet. / [RU] Пока слоты GUI не обновлены.
		update = false;
		// [EN] Loop render entity GUI slots. / [RU] Цикл по слотам GUI.
		for( j = 0; j < MAX_RENDERENTITY_GUI; j++ ) {
			// [EN] Slot currently has a GUI? / [RU] В слоте есть GUI?
			if ( ent->GetRenderEntity()->gui[ j ] ) {
				// [EN] Restore normal GUI declaration gui (slot 0) or guiN (slots 1+). / [RU] Восстановить обычный GUI gui (слот 0) или guiN (слоты 1+).
				ent->GetRenderEntity()->gui[ j ] = uiManager->FindGui( ent->spawnArgs.GetString( j == 0 ? "gui" : va( "gui%d", j+1 ) ) );
				// [EN] Mark updated. / [RU] Отметить изменение.
				update = true;
			}
		}
		// [EN] Any GUI changed? / [RU] GUI изменён?
		if ( update ) {
			// [EN] Refresh render entity visuals. / [RU] Обновить визуал сущности рендера.
			ent->UpdateVisuals();
			// [EN] Present render entity. / [RU] Отправить сущность рендера в мир.
			ent->Present();
		}
	}

	// [EN] Get local player. / [RU] Получить локального игрока.
	idPlayer *player = gameLocal.GetLocalPlayer();
	// [EN] Clear influence HUD level. / [RU] Сбросить уровень влияния HUD.
	player->SetInfluenceLevel( 0 );
	// [EN] Remove influence view material/skin. / [RU] Убрать материал/скин влияния на вид.
	player->SetInfluenceView( NULL, NULL, 0.0f, NULL );
	// [EN] Clear influence FOV. / [RU] Сбросить influence FOV.
	player->SetInfluenceFov( 0 );
	// [EN] Clear global world material. / [RU] Сбросить глобальный материал мира.
	gameLocal.SetGlobalMaterial( NULL );
	// [EN] Read fadeWorldSounds duration. / [RU] Прочитать длительность fadeWorldSounds.
	float fadeTime = spawnArgs.GetFloat( "fadeWorldSounds" );
	// [EN] World fade configured? / [RU] Приглушение мира настроено?
	if ( fadeTime ) {
		// [EN] Fade sound class 0 back to 0 dB over half fadeTime. / [RU] Вернуть класс звука 0 к 0 дБ за половину fadeTime.
		gameSoundWorld->FadeSoundClasses( 0, 0.0f, fadeTime / 2.0f );
	}

}

/*
===============================================================================

idTarget_SetKeyVal

===============================================================================
*/

// [EN] Register idTarget_SetKeyVal class (sets key/value spawnargs on targets). / [RU] Регистрация класса idTarget_SetKeyVal (задаёт spawnargs ключ/значение целям).
CLASS_DECLARATION( idTarget, idTarget_SetKeyVal )
	// [EN] Bind EV_Activate to idTarget_SetKeyVal::Event_Activate. / [RU] Привязать EV_Activate к idTarget_SetKeyVal::Event_Activate.
	EVENT( EV_Activate,	idTarget_SetKeyVal::Event_Activate )
// [EN] End idTarget_SetKeyVal class declaration. / [RU] Конец объявления класса idTarget_SetKeyVal.
END_CLASS

/*
================
idTarget_SetKeyVal::Event_Activate
================
*/
/*
================
[EN] idTarget_SetKeyVal::Event_Activate: for each valid target, iterates all
     spawnargs with prefix "keyval". Each value is "key;value"; if semicolon
     found at n>0, splits key=left(n), val=right(len-n-1), sets
     ent->spawnArgs[key]=val; for every occupied render-entity GUI slot, if key
     starts with "gui_" also calls gui->SetStateString(key,val) and
     StateChanged(gameLocal.time). After all pairs calls
     ent->UpdateChangeableSpawnArgs(NULL), UpdateVisuals(), Present(). Used to
     change entity behavior/visuals/GUI text from script triggers (e.g. unlock
     doors, alter script states, update screen text).
[RU] idTarget_SetKeyVal::Event_Activate: для каждой существующей цели
     перебирает spawnargs с префиксом "keyval". Значение имеет вид
     "ключ;значение"; если ';' найдена в позиции n>0, key=left(n),
     val=right(len-n-1), затем ent->spawnArgs[key]=val. Для каждого занятого слота
     GUI сущности рендера, если ключ начинается с "gui_", вызывает
     gui->SetStateString(key,val) и StateChanged(gameLocal.time). В конце вызывает
     UpdateChangeableSpawnArgs(NULL), UpdateVisuals(), Present(). Меняет
     поведение/визуал/GUI-текст сущностей по триггерам (скриптовые состояния,
     надписи на экранах).
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_SetKeyVal::Event_Activate( idEntity *activator ) {
	// [EN] Local target loop index. / [RU] Локальный индекс цикла по целям.
	int i;
	// [EN] Local key and value strings. / [RU] Локальные строки ключа и значения.
	idStr key, val;
	// [EN] Local target entity pointer. / [RU] Локальный указатель цели.
	idEntity *ent;
	// [EN] Local spawnarg iterator pointer. / [RU] Локальный указатель итератора spawnarg.
	const idKeyValue *kv;
	// [EN] Local semicolon index. / [RU] Локальный индекс точки с запятой.
	int n;

	// [EN] Loop over all targets. / [RU] Цикл по всем целям.
	for( i = 0; i < targets.Num(); i++ ) {
		// [EN] Resolve target entity. / [RU] Получить сущность цели.
		ent = targets[ i ].GetEntity();
		// [EN] Target exists? / [RU] Цель существует?
		if ( ent ) {
			// [EN] First keyval spawnarg on this target. / [RU] Первый spawnarg keyval этого target.
			kv = spawnArgs.MatchPrefix("keyval");
			// [EN] Iterate all keyval* spawnargs. / [RU] Обойти все spawnargs keyval*.
			while ( kv ) {
				// [EN] Find ';' splitting key and value. / [RU] Найти ';', разделяющую ключ и значение.
				n = kv->GetValue().Find( ";" );
				// [EN] Separator not at position 0 and present? / [RU] Разделитель есть и не в позиции 0?
				if ( n > 0 ) {
					// [EN] Key is substring before ';'. / [RU] Ключ — подстрока до ';'.
					key = kv->GetValue().Left( n );
					// [EN] Value is substring after ';'. / [RU] Значение — подстрока после ';'.
					val = kv->GetValue().Right( kv->GetValue().Length() - n - 1 );
					// [EN] Set key/value in target's spawnArgs. / [RU] Записать ключ/значение в spawnArgs цели.
					ent->spawnArgs.Set( key, val );
					// [EN] Loop over render entity GUI slots. / [RU] Цикл по слотам GUI сущности рендера.
					for ( int j = 0; j < MAX_RENDERENTITY_GUI; j++ ) {
						// [EN] GUI slot occupied? / [RU] Слот GUI занят?
						if ( ent->GetRenderEntity()->gui[ j ] ) {
							// [EN] Key begins with gui_ prefix? / [RU] Ключ начинается с gui_?
							if ( idStr::Icmpn( key, "gui_", 4 ) == 0 ) {
								// [EN] Push key/value into GUI state string. / [RU] Передать ключ/значение в строку состояния GUI.
								ent->GetRenderEntity()->gui[ j ]->SetStateString( key, val );
								// [EN] Notify GUI state changed at current game time. / [RU] Уведомить GUI об изменении состояния на текущее время.
								ent->GetRenderEntity()->gui[ j ]->StateChanged( gameLocal.time );
							}
						}
					}
				}
				// [EN] Move to next keyval spawnarg. / [RU] Перейти к следующему spawnarg keyval.
				kv = spawnArgs.MatchPrefix( "keyval", kv );
			}
			// [EN] Re-parse changeable spawnargs on target. / [RU] Перечитать изменяемые spawnargs цели.
			ent->UpdateChangeableSpawnArgs( NULL );
			// [EN] Refresh target visuals. / [RU] Обновить визуал цели.
			ent->UpdateVisuals();
			// [EN] Present target render entity. / [RU] Отправить сущность рендера цели в мир.
			ent->Present();
		}
	}
}

/*
===============================================================================

idTarget_SetFov

===============================================================================
*/

// [EN] Register idTarget_SetFov class (smoothly changes player FOV). / [RU] Регистрация класса idTarget_SetFov (плавно меняет FOV игрока).
CLASS_DECLARATION( idTarget, idTarget_SetFov )
	// [EN] Bind EV_Activate to idTarget_SetFov::Event_Activate. / [RU] Привязать EV_Activate к idTarget_SetFov::Event_Activate.
	EVENT( EV_Activate,	idTarget_SetFov::Event_Activate )
// [EN] End idTarget_SetFov class declaration. / [RU] Конец объявления класса idTarget_SetFov.
END_CLASS


/*
================
idTarget_SetFov::Save
================
*/
/*
================
[EN] idTarget_SetFov::Save: saves the four fields of fovSetting
     (idInterpolate<int>): start time, duration, start value and end value, so
     mid-transition FOV survives save/load.
[RU] idTarget_SetFov::Save: сохраняет четыре поля fovSetting
     (idInterpolate<int>): время старта, длительность, начальное и конечное
     значения — чтобы незавершённый переход FOV пережил сохранение/загрузку.
@param savefile [EN] Savegame writer / [RU] Объект записи сохранения
================
*/
void idTarget_SetFov::Save( idSaveGame *savefile ) const {

	// [EN] Save FOV interpolation start time. / [RU] Сохранить время старта FOV.
	savefile->WriteFloat( fovSetting.GetStartTime() );
	// [EN] Save FOV interpolation duration. / [RU] Сохранить длительность FOV.
	savefile->WriteFloat( fovSetting.GetDuration() );
	// [EN] Save FOV start value. / [RU] Сохранить начальный FOV.
	savefile->WriteFloat( fovSetting.GetStartValue() );
	// [EN] Save FOV end value. / [RU] Сохранить конечный FOV.
	savefile->WriteFloat( fovSetting.GetEndValue() );
}

/*
================
idTarget_SetFov::Restore
================
*/
/*
================
[EN] idTarget_SetFov::Restore: reads four floats into temp setting and applies
     them to fovSetting start time, duration, start value and end value, then
     calls fovSetting.GetCurrentValue(gameLocal.time) to evaluate/cache current
     FOV at load time.
[RU] idTarget_SetFov::Restore: читает четыре float во временную setting и
     применяет их к fovSetting (start time, duration, start/end value), затем
     вызывает fovSetting.GetCurrentValue(gameLocal.time), чтобы вычислить текущий
     FOV на момент загрузки.
@param savefile [EN] Savegame reader / [RU] Объект чтения сохранения
================
*/
void idTarget_SetFov::Restore( idRestoreGame *savefile ) {
	// [EN] Local temp float for each saved field. / [RU] Локальный временный float для каждого поля.
	float setting;

	// [EN] Read saved start time. / [RU] Прочитать время старта.
	savefile->ReadFloat( setting );
	// [EN] Apply start time to fovSetting. / [RU] Применить время старта к fovSetting.
	fovSetting.SetStartTime( setting );
	// [EN] Read saved duration. / [RU] Прочитать длительность.
	savefile->ReadFloat( setting );
	// [EN] Apply duration. / [RU] Применить длительность.
	fovSetting.SetDuration( setting );
	// [EN] Read saved start value. / [RU] Прочитать начальное значение.
	savefile->ReadFloat( setting );
	// [EN] Apply start value. / [RU] Применить начальное значение.
	fovSetting.SetStartValue( setting );
	// [EN] Read saved end value. / [RU] Прочитать конечное значение.
	savefile->ReadFloat( setting );
	// [EN] Apply end value. / [RU] Применить конечное значение.
	fovSetting.SetEndValue( setting );

	// [EN] Evaluate current FOV at load time (side effect caches interpolation). / [RU] Вычислить текущий FOV при загрузке (кеширует интерполяцию).
	fovSetting.GetCurrentValue( gameLocal.time );
}

/*
================
idTarget_SetFov::Event_Activate
================
*/
/*
================
[EN] idTarget_SetFov::Event_Activate: marks cinematic=true (works during
     cutscenes), gets local player, initializes fovSetting from player's
     DefaultFov (or cvar g_fov if no player) to spawnarg "fov" over
     SEC2MS(spawnarg "time") ms, and enables TH_THINK. Think then drives
     player->SetInfluenceFov each frame until done. Used for scripted zoom/FOV
     changes in cutscenes and dramatic moments.
[RU] idTarget_SetFov::Event_Activate: ставит cinematic=true (работает в
     кат-сценах), берёт локального игрока, инициализирует fovSetting от его
     DefaultFov (или cvar g_fov без игрока) до spawnarg "fov" за
     SEC2MS(spawnarg "time") мс и включает TH_THINK. Think затем каждый кадр
     задаёт player->SetInfluenceFov до завершения. Используется для скриптовых
     приближений/FOV в кат-сценах.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_SetFov::Event_Activate( idEntity *activator ) {
	// [EN] Existing comment translated: always allow during cinematics. / [RU] Перевод комментария: разрешить всегда, в том числе в кат-сценах.
	// always allow during cinematics
	// [EN] Mark as active during cinematic. / [RU] Пометить как работающий в кат-сценах.
	cinematic = true;

	// [EN] Get local player pointer (may be NULL). / [RU] Получить локального игрока (может быть NULL).
	idPlayer *player = gameLocal.GetLocalPlayer();
	// [EN] Init FOV interpolation from DefaultFov/g_fov to "fov" over "time" s. / [RU] Запустить интерполяцию FOV от DefaultFov/g_fov до "fov" за "time" с.
	fovSetting.Init( gameLocal.time, SEC2MS( spawnArgs.GetFloat( "time" ) ), player ? player->DefaultFov() : g_fov.GetFloat(), spawnArgs.GetFloat( "fov" ) );
	// [EN] Enable Think to push FOV values. / [RU] Включить Think для передачи FOV.
	BecomeActive( TH_THINK );
}

/*
================
idTarget_SetFov::Think
================
*/
/*
================
[EN] idTarget_SetFov::Think: while TH_THINK is active gets local player and
     applies current fovSetting value at gameLocal.time via
     player->SetInfluenceFov(); when interpolation done resets influence FOV to
     0.0 and stops TH_THINK; if not thinking clears TH_ALL.
[RU] idTarget_SetFov::Think: пока TH_THINK активен, берёт локального игрока
     и применяет текущее значение fovSetting на gameLocal.time через
     player->SetInfluenceFov(); по завершении интерполяции сбрасывает influence
     FOV в 0.0 и снимает TH_THINK; если не думает — сбрасывает TH_ALL.
================
*/
void idTarget_SetFov::Think( void ) {
	// [EN] Active FOV Think? / [RU] Активный Think FOV?
	if ( thinkFlags & TH_THINK ) {
		// [EN] Get local player pointer. / [RU] Получить локального игрока.
		idPlayer *player = gameLocal.GetLocalPlayer();
		// [EN] Apply interpolated FOV to player camera. / [RU] Применить интерполированный FOV к камере игрока.
		player->SetInfluenceFov( fovSetting.GetCurrentValue( gameLocal.time ) );
		// [EN] FOV animation complete? / [RU] Анимация FOV завершена?
		if ( fovSetting.IsDone( gameLocal.time ) ) {
			// [EN] Reset influence FOV to normal 0. / [RU] Сбросить influence FOV в обычный 0.
			player->SetInfluenceFov( 0.0f );
			// [EN] Stop Think. / [RU] Остановить Think.
			BecomeInactive( TH_THINK );
		}
	// [EN] Not thinking. / [RU] Не в think.
	} else {
		// [EN] Clear all think flags. / [RU] Сбросить все флаги think.
		BecomeInactive( TH_ALL );
	}
}


/*
===============================================================================

idTarget_SetPrimaryObjective

===============================================================================
*/

// [EN] Register idTarget_SetPrimaryObjective class (sets HUD primary objective text). / [RU] Регистрация класса idTarget_SetPrimaryObjective (задаёт текст основной задачи HUD).
CLASS_DECLARATION( idTarget, idTarget_SetPrimaryObjective )
	// [EN] Bind EV_Activate to idTarget_SetPrimaryObjective::Event_Activate. / [RU] Привязать EV_Activate к idTarget_SetPrimaryObjective::Event_Activate.
	EVENT( EV_Activate,	idTarget_SetPrimaryObjective::Event_Activate )
// [EN] End idTarget_SetPrimaryObjective class declaration. / [RU] Конец объявления класса idTarget_SetPrimaryObjective.
END_CLASS

/*
================
idTarget_SetPrimaryObjective::Event_Activate
================
*/
/*
================
[EN] idTarget_SetPrimaryObjective::Event_Activate: gets local player; if
     player and player->objectiveSystem exist, sets GUI state string
     "missionobjective" to spawnarg "text" or localized fallback
     common->GetLanguageDict()->GetString("#str_04253"). Updates the primary
     mission objective text shown on the PDA/HUD during map script events.
[RU] idTarget_SetPrimaryObjective::Event_Activate: берёт локального игрока;
     если игрок и player->objectiveSystem существуют, ставит строку состояния
     "missionobjective" из spawnarg "text" или локализованного запасного текста
     common->GetLanguageDict()->GetString("#str_04253"). Обновляет текст основной
     задачи на КПК/HUD во время скриптовых событий карты.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_SetPrimaryObjective::Event_Activate( idEntity *activator ) {
	// [EN] Get local player. / [RU] Получить локального игрока.
	idPlayer *player = gameLocal.GetLocalPlayer();
	// [EN] Player and objective GUI system available? / [RU] Игрок и GUI системы задач доступны?
	if ( player && player->objectiveSystem ) {
		// [EN] Set missionobjective text from spawnarg text or localized fallback. / [RU] Задать текст missionobjective из spawnarg text или локализованного запасного текста.
		player->objectiveSystem->SetStateString( "missionobjective", spawnArgs.GetString( "text", common->GetLanguageDict()->GetString( "#str_04253" ) ) );
	}
}

/*
===============================================================================

idTarget_LockDoor

===============================================================================
*/

// [EN] Register idTarget_LockDoor class (toggles/sets idDoor lock status). / [RU] Регистрация класса idTarget_LockDoor (переключает/задаёт замок idDoor).
CLASS_DECLARATION( idTarget, idTarget_LockDoor )
	// [EN] Bind EV_Activate to idTarget_LockDoor::Event_Activate. / [RU] Привязать EV_Activate к idTarget_LockDoor::Event_Activate.
	EVENT( EV_Activate,	idTarget_LockDoor::Event_Activate )
// [EN] End idTarget_LockDoor class declaration. / [RU] Конец объявления класса idTarget_LockDoor.
END_CLASS

/*
================
idTarget_LockDoor::Event_Activate
================
*/
/*
================
[EN] idTarget_LockDoor::Event_Activate: reads integer spawnarg "locked"
     (default 1). For each valid target that is idDoor: if door IsLocked(),
     calls Lock(0) to unlock; otherwise calls Lock(lock) to lock with requested
     lock flag. Toggles locked state of doors; affects whether the player can
     open scripted doors after events (e.g. lockdown/release).
[RU] idTarget_LockDoor::Event_Activate: читает целый spawnarg "locked"
     (по умолчанию 1). Для каждой существующей цели-idDoor: если дверь IsLocked(),
     вызывает Lock(0) (отпереть); иначе Lock(lock) (запереть с заданным флагом).
     Переключает замок дверей; влияет на возможность открыть скриптовые двери
     после событий (блокировка/освобождение).
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_LockDoor::Event_Activate( idEntity *activator ) {
	// [EN] Local target loop index. / [RU] Локальный индекс цикла по целям.
	int i;
	// [EN] Local target entity pointer. / [RU] Локальный указатель цели.
	idEntity *ent;
	// [EN] Local lock value to apply when locking. / [RU] Локальное значение замка при запирании.
	int lock;

	// [EN] Read locked spawnarg (default 1). / [RU] Прочитать spawnarg locked (по умолчанию 1).
	lock = spawnArgs.GetInt( "locked", "1" );
	// [EN] Loop all targets. / [RU] Цикл по всем целям.
	for( i = 0; i < targets.Num(); i++ ) {
		// [EN] Resolve target entity. / [RU] Получить сущность цели.
		ent = targets[ i ].GetEntity();
		// [EN] Target exists and is a door? / [RU] Цель существует и является дверью?
		if ( ent && ent->IsType( idDoor::Type ) ) {
			// [EN] Door currently locked? / [RU] Дверь сейчас заперта?
			if ( static_cast<idDoor *>( ent )->IsLocked() ) {
				// [EN] Unlock door (lock flag 0). / [RU] Разблокировать дверь (флаг 0).
				static_cast<idDoor *>( ent )->Lock( 0 );
			// [EN] Door not locked. / [RU] Дверь не заперта.
			} else {
				// [EN] Lock door with configured lock value. / [RU] Запереть дверь с заданным значением замка.
				static_cast<idDoor *>( ent )->Lock( lock );
			}
		}
	}
}

/*
===============================================================================

idTarget_CallObjectFunction

===============================================================================
*/

// [EN] Register idTarget_CallObjectFunction class (calls script function on targets). / [RU] Регистрация класса idTarget_CallObjectFunction (вызывает скриптовую функцию целей).
CLASS_DECLARATION( idTarget, idTarget_CallObjectFunction )
	// [EN] Bind EV_Activate to idTarget_CallObjectFunction::Event_Activate. / [RU] Привязать EV_Activate к idTarget_CallObjectFunction::Event_Activate.
	EVENT( EV_Activate,	idTarget_CallObjectFunction::Event_Activate )
// [EN] End idTarget_CallObjectFunction class declaration. / [RU] Конец объявления класса idTarget_CallObjectFunction.
END_CLASS

/*
================
idTarget_CallObjectFunction::Event_Activate
================
*/
/*
================
[EN] idTarget_CallObjectFunction::Event_Activate: reads spawnarg "call"
     (script function name). For each valid target with non-empty
     scriptObject: resolves function in target's script object; fatal
     gameLocal.Error if function not found, if it does not take exactly 1
     parameter, or if entity scriptObject type does not inherit the function's
     parameter type. Otherwise creates new idThread, calls
     thread->CallFunction(ent, func, true) (true = delay start?) and
     thread->Start(). Used by map scripts to trigger entity script methods
     (e.g. open/close/activate behavior) from target chains.
[RU] idTarget_CallObjectFunction::Event_Activate: читает spawnarg "call" (имя
     скриптовой функции). Для каждой существующей цели с непустым scriptObject:
     ищет функцию, при отсутствии/неверном числе параметров (нужен ровно 1)/
     несовместимом типе параметра — фатальный gameLocal.Error. Иначе создаёт
     новый idThread, вызывает thread->CallFunction(ent, func, true) и
     thread->Start(). Используется скриптами карт для вызова методов сущностей
     из цепочек target.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_CallObjectFunction::Event_Activate( idEntity *activator ) {
	// [EN] Local target loop index. / [RU] Локальный индекс цикла по целям.
	int					i;
	// [EN] Local target entity pointer. / [RU] Локальный указатель цели.
	idEntity			*ent;
	// [EN] Local resolved script function pointer. / [RU] Локальный указатель скриптовой функции.
	const function_t	*func;
	// [EN] Local function name string. / [RU] Локальная строка имени функции.
	const char			*funcName;
	// [EN] Local new script thread pointer. / [RU] Локальный указатель нового потока скрипта.
	idThread			*thread;

	// [EN] Read script function name spawnarg "call". / [RU] Прочитать имя функции из spawnarg call.
	funcName = spawnArgs.GetString( "call" );
	// [EN] Loop all targets. / [RU] Цикл по всем целям.
	for( i = 0; i < targets.Num(); i++ ) {
		// [EN] Resolve target entity. / [RU] Получить сущность цели.
		ent = targets[ i ].GetEntity();
		// [EN] Target exists and has a script object? / [RU] Цель существует и имеет script object?
		if ( ent && ent->scriptObject.HasObject() ) {
			// [EN] Resolve function on entity's script object. / [RU] Найти функцию в script object сущности.
			func = ent->scriptObject.GetFunction( funcName );
			// [EN] Function missing? / [RU] Функция не найдена?
			if ( !func ) {
				// [EN] Fatal error: function not found on entity. / [RU] Фатальная ошибка: функция не найдена у сущности.
				gameLocal.Error( "Function '%s' not found on entity '%s' for function call from '%s'", funcName, ent->name.c_str(), name.c_str() );
			}
			// [EN] Function must take exactly one parameter (the entity). / [RU] Функция должна принимать ровно один параметр (сущность).
			if ( func->type->NumParameters() != 1 ) {
				// [EN] Fatal error: wrong parameter count. / [RU] Фатальная ошибка: неверное число параметров.
				gameLocal.Error( "Function '%s' on entity '%s' has the wrong number of parameters for function call from '%s'", funcName, ent->name.c_str(), name.c_str() );
			}
			// [EN] Entity script type must inherit function's first parameter type. / [RU] Тип скрипта сущности должен наследовать тип первого параметра функции.
			if ( !ent->scriptObject.GetTypeDef()->Inherits( func->type->GetParmType( 0 ) ) ) {
				// [EN] Fatal error: incompatible parameter type. / [RU] Фатальная ошибка: несовместимый тип параметра.
				gameLocal.Error( "Function '%s' on entity '%s' is the wrong type for function call from '%s'", funcName, ent->name.c_str(), name.c_str() );
			}
			// [EN] Existing comment translated: create a thread and call the function. / [RU] Перевод комментария: создать поток и вызвать функцию.
			// create a thread and call the function
			// [EN] Allocate new script thread. / [RU] Выделить новый поток скрипта.
			thread = new idThread();
			// [EN] Bind function call with target entity as parameter; true = wait for completion? / [RU] Привязать вызов функции с целью как параметром; true — ждать завершения?
			thread->CallFunction( ent, func, true );
			// [EN] Start executing thread. / [RU] Запустить выполнение потока.
			thread->Start();
		}
	}
}


/*
===============================================================================

idTarget_EnableLevelWeapons

===============================================================================
*/

// [EN] Register idTarget_EnableLevelWeapons class (enables/disables weapons). / [RU] Регистрация класса idTarget_EnableLevelWeapons (включает/отключает оружие).
CLASS_DECLARATION( idTarget, idTarget_EnableLevelWeapons )
	// [EN] Bind EV_Activate to idTarget_EnableLevelWeapons::Event_Activate. / [RU] Привязать EV_Activate к idTarget_EnableLevelWeapons::Event_Activate.
	EVENT( EV_Activate,	idTarget_EnableLevelWeapons::Event_Activate )
// [EN] End idTarget_EnableLevelWeapons class declaration. / [RU] Конец объявления класса idTarget_EnableLevelWeapons.
END_CLASS

/*
================
idTarget_EnableLevelWeapons::Event_Activate
================
*/
/*
================
[EN] idTarget_EnableLevelWeapons::Event_Activate: sets world spawnarg
     "no_Weapons" to spawnarg "disable" boolean. If disable is true, loops
     over all gameLocal.numClients slots and sends EV_Player_DisableWeapon to
     each existing client entity. Otherwise reads spawnarg "weapon" and for
     each client sends EV_Player_EnableWeapon, and if weapon name non-empty
     posts EV_Player_SelectWeapon with 0.5 s delay to select it. Used to strip
     or restore player weapons during scripted level segments/boss fights.
[RU] idTarget_EnableLevelWeapons::Event_Activate: ставит мировой spawnarg
     "no_Weapons" в значение spawnarg "disable". Если disable истинен, обходит
     все слоты gameLocal.numClients и шлёт EV_Player_DisableWeapon каждой
     существующей сущности клиента. Иначе читает spawnarg "weapon" и каждой
     сущности клиента шлёт EV_Player_EnableWeapon, а при непустом имени оружия
     ставит EV_Player_SelectWeapon с задержкой 0.5 с. Применяется для отбора или
     возврата оружия в скриптовых сегментах/босс-аренах.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_EnableLevelWeapons::Event_Activate( idEntity *activator ) {
	// [EN] Local client loop index. / [RU] Локальный индекс цикла по клиентам.
	int i;
	// [EN] Local weapon spawnarg string pointer. / [RU] Локальный указатель строки оружия.
	const char *weap;

	// [EN] Set world's no_Weapons flag to disable value. / [RU] Задать мировой флаг no_Weapons значением disable.
	gameLocal.world->spawnArgs.SetBool( "no_Weapons", spawnArgs.GetBool( "disable" ) );

	// [EN] Disable weapons requested? / [RU] Запрошено отключение оружия?
	if ( spawnArgs.GetBool( "disable" ) ) {
		// [EN] Loop over all client slots. / [RU] Цикл по слотам клиентов.
		for( i = 0; i < gameLocal.numClients; i++ ) {
			// [EN] Client entity exists? / [RU] Сущность клиента есть?
			if ( gameLocal.entities[ i ] ) {
				// [EN] Send disable-weapon event immediately. / [RU] Отправить событие отключения оружия сразу.
				gameLocal.entities[ i ]->ProcessEvent( &EV_Player_DisableWeapon );
			}
		}
	// [EN] Enable weapons requested. / [RU] Запрошено включение оружия.
	} else {
		// [EN] Read weapon name to select after enabling. / [RU] Прочитать имя оружия для выбора после включения.
		weap = spawnArgs.GetString( "weapon" );
		// [EN] Loop over all client slots. / [RU] Цикл по слотам клиентов.
		for( i = 0; i < gameLocal.numClients; i++ ) {
			// [EN] Client entity exists? / [RU] Сущность клиента есть?
			if ( gameLocal.entities[ i ] ) {
				// [EN] Send enable-weapon event immediately. / [RU] Отправить событие включения оружия сразу.
				gameLocal.entities[ i ]->ProcessEvent( &EV_Player_EnableWeapon );
				// [EN] Weapon name configured? / [RU] Имя оружия задано?
				if ( weap && weap[ 0 ] ) {
					// [EN] Select configured weapon after 0.5 s delay. / [RU] Выбрать указанное оружие через 0.5 с.
					gameLocal.entities[ i ]->PostEventSec( &EV_Player_SelectWeapon, 0.5f, weap );
				}
			}
		}
	}
}

/*
===============================================================================

idTarget_Tip

===============================================================================
*/

// [EN] Event EV_TipOff: delayed check hiding HUD tip when player moved away. / [RU] Событие EV_TipOff: отложенная проверка сокрытия подсказки при уходе игрока.
const idEventDef EV_TipOff( "<TipOff>" );
// [EN] External event EV_GetPlayerPos (defined elsewhere): captures player origin after tip shown. / [RU] Внешнее событие EV_GetPlayerPos (определено в другом месте): запоминает позицию игрока после показа подсказки.
extern const idEventDef EV_GetPlayerPos( "<getplayerpos>" );

// [EN] Register idTarget_Tip class (shows HUD tip and auto-hides on movement). / [RU] Регистрация класса idTarget_Tip (показывает подсказку HUD и скрывает при движении).
CLASS_DECLARATION( idTarget, idTarget_Tip )
	// [EN] Bind EV_Activate to idTarget_Tip::Event_Activate. / [RU] Привязать EV_Activate к idTarget_Tip::Event_Activate.
	EVENT( EV_Activate,		idTarget_Tip::Event_Activate )
	// [EN] Bind EV_TipOff to idTarget_Tip::Event_TipOff. / [RU] Привязать EV_TipOff к idTarget_Tip::Event_TipOff.
	EVENT( EV_TipOff,		idTarget_Tip::Event_TipOff )
	// [EN] Bind EV_GetPlayerPos to idTarget_Tip::Event_GetPlayerPos. / [RU] Привязать EV_GetPlayerPos к idTarget_Tip::Event_GetPlayerPos.
	EVENT( EV_GetPlayerPos,	idTarget_Tip::Event_GetPlayerPos )
// [EN] End idTarget_Tip class declaration. / [RU] Конец объявления класса idTarget_Tip.
END_CLASS


/*
================
idTarget_Tip::idTarget_Tip
================
*/
/*
================
[EN] idTarget_Tip::idTarget_Tip: constructor zeroes stored playerPos vector
     (position recorded when tip is shown, used for auto-hide distance check).
[RU] idTarget_Tip::idTarget_Tip: конструктор обнуляет вектор playerPos
     (позиция при показе подсказки, используется для проверки дистанции
     автоскрытия).
================
*/
idTarget_Tip::idTarget_Tip( void ) {
	// [EN] Zero stored player position. / [RU] Обнулить сохранённую позицию игрока.
	playerPos.Zero();
}

/*
================
idTarget_Tip::Spawn
================
*/
/*
================
[EN] idTarget_Tip::Spawn: empty override in stock code; tip target requires no
     spawn-time initialization. Kept for class interface.
[RU] idTarget_Tip::Spawn: пустое переопределение в оригинале; target-подсказке
     не нужна инициализация при спавне. Оставлено для интерфейса класса.
================
*/
void idTarget_Tip::Spawn( void ) {
}

/*
================
idTarget_Tip::Save
================
*/
/*
================
[EN] idTarget_Tip::Save: writes playerPos vector to savegame so the 96-unit
     movement auto-hide check keeps its reference point after loading.
[RU] idTarget_Tip::Save: записывает вектор playerPos в сохранение, чтобы
     проверка автоскрытия при перемещении на 96 юнитов сохранила точку отсчёта
     после загрузки.
@param savefile [EN] Savegame writer / [RU] Объект записи сохранения
================
*/
void idTarget_Tip::Save( idSaveGame *savefile ) const {
	// [EN] Save recorded player position. / [RU] Сохранить запомненную позицию игрока.
	savefile->WriteVec3( playerPos );
}

/*
================
idTarget_Tip::Restore
================
*/
/*
================
[EN] idTarget_Tip::Restore: reads playerPos vector from savegame, undoing
     Save. Ensures tip stays anchored to the same world location after load.
[RU] idTarget_Tip::Restore: читает вектор playerPos из сохранения (отмена
     Save). Подсказка остаётся привязана к той же мировой точке после загрузки.
@param savefile [EN] Savegame reader / [RU] Объект чтения сохранения
================
*/
void idTarget_Tip::Restore( idRestoreGame *savefile ) {
	// [EN] Restore recorded player position. / [RU] Восстановить позицию игрока.
	savefile->ReadVec3( playerPos );
}

/*
================
idTarget_Tip::Event_Activate
================
*/
/*
================
[EN] idTarget_Tip::Event_GetPlayerPos: gets local player; if present stores
     player's physics origin into playerPos and posts EV_TipOff after 100 ms
     to begin checking whether the player walked away. Queued 2000 ms after
     tip activation so the player has time to read the tip.
[RU] idTarget_Tip::Event_GetPlayerPos: берёт локального игрока; если он есть,
     сохраняет origin его физики в playerPos и ставит EV_TipOff через 100 мс для
     начала проверки ухода игрока. Ставится через 2000 мс после активации
     подсказки, чтобы игрок успел её прочитать.
================
*/
void idTarget_Tip::Event_GetPlayerPos( void ) {
	// [EN] Get local player. / [RU] Получить локального игрока.
	idPlayer *player = gameLocal.GetLocalPlayer();
	// [EN] Player exists? / [RU] Игрок существует?
	if ( player ) {
		// [EN] Record player's world origin. / [RU] Запомнить мировое положение игрока.
		playerPos = player->GetPhysics()->GetOrigin();
		// [EN] Start distance check in 100 ms. / [RU] Начать проверку дистанции через 100 мс.
		PostEventMS( &EV_TipOff, 100 );
	}
}

/*
================
idTarget_Tip::Event_Activate
================
*/
/*
================
[EN] idTarget_Tip::Event_Activate: gets local player. If a tip is already
     visible (player->IsTipVisible()), re-posts EV_Activate with same activator
     after 5.1 s and returns (try again later). Otherwise calls
     ShowTip(spawnarg "text_title", spawnarg "text_tip", false) and posts
     EV_GetPlayerPos after 2000 ms to anchor auto-hide position. Shows
     tutorial/hint text to player.
[RU] idTarget_Tip::Event_Activate: берёт локального игрока. Если подсказка
     уже видна (IsTipVisible()), перезапускает EV_Activate с тем же активатором
     через 5.1 с и выходит. Иначе вызывает ShowTip(spawnarg "text_title",
     spawnarg "text_tip", false) и ставит EV_GetPlayerPos через 2000 мс для
     привязки позиции автоскрытия. Показывает игроку обучающий/подсказывающий
     текст.
@param activator [EN] Entity that activated this target / [RU] Сущность, активировавшая target
================
*/
void idTarget_Tip::Event_Activate( idEntity *activator ) {
	// [EN] Get local player. / [RU] Получить локального игрока.
	idPlayer *player = gameLocal.GetLocalPlayer();
	// [EN] Player exists? / [RU] Игрок существует?
	if ( player ) {
		// [EN] Another tip already visible? / [RU] Другая подсказка уже видна?
		if ( player->IsTipVisible() ) {
			// [EN] Retry activation in 5.1 seconds. / [RU] Повторить активацию через 5.1 с.
			PostEventSec( &EV_Activate, 5.1f, activator );
			// [EN] Stop this attempt. / [RU] Прекратить эту попытку.
			return;
		}
		// [EN] Show tip title/text without pause. / [RU] Показать заголовок/текст подсказки без паузы.
		player->ShowTip( spawnArgs.GetString( "text_title" ), spawnArgs.GetString( "text_tip" ), false );
		// [EN] Anchor player position after 2000 ms. / [RU] Запомнить позицию игрока через 2000 мс.
		PostEventMS( &EV_GetPlayerPos, 2000 );
	}
}

/*
================
idTarget_Tip::Event_TipOff
================
*/
/*
================
[EN] idTarget_Tip::Event_TipOff: gets local player; if present computes
     displacement from stored playerPos to current physics origin. If length
     > 96.0 game units, calls player->HideTip(); otherwise re-posts EV_TipOff
     after 100 ms to keep polling. Auto-hides hint when player walks away.
[RU] idTarget_Tip::Event_TipOff: берёт локального игрока; если он есть,
     считает смещение от сохранённого playerPos до текущего origin физики. При
     длине > 96.0 юнитов вызывает player->HideTip(); иначе снова ставит EV_TipOff
     через 100 мс. Автоскрывает подсказку, когда игрок уходит.
================
*/
void idTarget_Tip::Event_TipOff( void ) {
	// [EN] Get local player. / [RU] Получить локального игрока.
	idPlayer *player = gameLocal.GetLocalPlayer();
	// [EN] Player exists? / [RU] Игрок существует?
	if ( player ) {
		// [EN] Local displacement from recorded tip position. / [RU] Локальное смещение от запомненной позиции подсказки.
		idVec3 v = player->GetPhysics()->GetOrigin() - playerPos;
		// [EN] Moved more than 96 units away? / [RU] Отошёл более чем на 96 юнитов?
		if ( v.Length() > 96.0f ) {
			// [EN] Hide the HUD tip. / [RU] Скрыть подсказку HUD.
			player->HideTip();
		// [EN] Still close to tip position. / [RU] Всё ещё рядом с местом подсказки.
		} else {
			// [EN] Check again in 100 ms. / [RU] Проверить снова через 100 мс.
			PostEventMS( &EV_TipOff, 100 );
		}
	}
}


/*
===============================================================================

idTarget_GiveSecurity

===============================================================================
*/

// [EN] Register idTarget_GiveSecurity class (gives security armor). / [RU] Регистрация класса idTarget_GiveSecurity (выдаёт защитную броню).
CLASS_DECLARATION( idTarget, idTarget_GiveSecurity )
// [EN] Bind EV_Activate to idTarget_GiveSecurity::Event_Activate. / [RU] Привязать EV_Activate к idTarget_GiveSecurity::Event_Activate.
EVENT( EV_Activate,	idTarget_GiveSecurity::Event_Activate )
// [EN] End idTarget_GiveSecurity class declaration. / [RU] Конец объявления класса idTarget_GiveSecurity.
END_CLASS

/*
================
idTarget_GiveEmail::Event_Activate
================
*/
/*
================
[EN] idTarget_GiveSecurity::Event_Activate: gets local player; if present
     calls player->GiveSecurity(spawnarg "text_security"), granting security
     armor and showing its pickup message. Note: the existing banner above
     mistakenly says idTarget_GiveEmail::Event_Activate (original quirk).
[RU] idTarget_GiveSecurity::Event_Activate: берёт локального игрока; если он
     есть, вызывает player->GiveSecurity(spawnarg "text_security"), выдавая
     защитную броню и показывая сообщение о подборе. Примечание: баннер выше по
     ошибке гласит idTarget_GiveEmail::Event_Activate (особенность оригинала).
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_GiveSecurity::Event_Activate( idEntity *activator ) {
	// [EN] Get local player. / [RU] Получить локального игрока.
	idPlayer *player = gameLocal.GetLocalPlayer();
	// [EN] Player exists? / [RU] Игрок существует?
	if ( player ) {
		// [EN] Give security armor with text_security message. / [RU] Выдать броню с сообщением text_security.
		player->GiveSecurity( spawnArgs.GetString( "text_security" ) );
	}
}


/*
===============================================================================

idTarget_RemoveWeapons

===============================================================================
*/

// [EN] Register idTarget_RemoveWeapons class (removes weapons from clients). / [RU] Регистрация класса idTarget_RemoveWeapons (отбирает оружие у клиентов).
CLASS_DECLARATION( idTarget, idTarget_RemoveWeapons )
// [EN] Bind EV_Activate to idTarget_RemoveWeapons::Event_Activate. / [RU] Привязать EV_Activate к idTarget_RemoveWeapons::Event_Activate.
EVENT( EV_Activate,	idTarget_RemoveWeapons::Event_Activate )
// [EN] End idTarget_RemoveWeapons class declaration. / [RU] Конец объявления класса idTarget_RemoveWeapons.
END_CLASS

/*
================
idTarget_RemoveWeapons::Event_Activate
================
*/
/*
================
[EN] idTarget_RemoveWeapons::Event_Activate: loops over all client slots
     (gameLocal.numClients); if client entity exists casts it to idPlayer,
     iterates all spawnargs with prefix "weapon" and removes each named weapon
     via player->RemoveWeapon(kv->GetValue()), then selects
     player->weapon_fists with force=true. Used in scripted segments where
     player must lose arsenal (e.g. before boss arena/weapon reset).
[RU] idTarget_RemoveWeapons::Event_Activate: обходит все слоты клиентов
     (gameLocal.numClients); если сущность клиента есть, приводит её к idPlayer,
     перебирает все spawnargs с префиксом "weapon" и удаляет каждое указанное
     оружие через player->RemoveWeapon(kv->GetValue()), затем принудительно
     выбирает player->weapon_fists. Используется в скриптовых сегментах, где
     игрок должен лишиться арсенала (перед босс-ареной/сбросом оружия).
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_RemoveWeapons::Event_Activate( idEntity *activator ) {
	// [EN] Loop over all client slots. / [RU] Цикл по слотам клиентов.
	for( int i = 0; i < gameLocal.numClients; i++ ) {
		// [EN] Client entity exists? / [RU] Сущность клиента есть?
		if ( gameLocal.entities[ i ] ) {
			// [EN] Cast client entity to player. / [RU] Привести сущность клиента к игроку.
			idPlayer *player = static_cast< idPlayer* >( gameLocal.entities[i] );
			// [EN] First weapon* spawnarg. / [RU] Первый spawnarg weapon*.
			const idKeyValue *kv = spawnArgs.MatchPrefix( "weapon", NULL );
			// [EN] Iterate weapon* spawnargs. / [RU] Обойти spawnargs weapon*.
			while ( kv ) {
				// [EN] Remove weapon named by this spawnarg value. / [RU] Удалить оружие из значения spawnarg.
				player->RemoveWeapon( kv->GetValue() );
				// [EN] Next weapon spawnarg. / [RU] Следующий spawnarg weapon.
				kv = spawnArgs.MatchPrefix( "weapon", kv );
			}
			// [EN] Force-select fists weapon as fallback. / [RU] Принудительно выбрать кулаки как запасное оружие.
			player->SelectWeapon( player->weapon_fists, true );
		}
	}
}


/*
===============================================================================

idTarget_LevelTrigger

===============================================================================
*/

// [EN] Register idTarget_LevelTrigger class (sets level trigger names for player). / [RU] Регистрация класса idTarget_LevelTrigger (задаёт имена триггеров уровня игроку).
CLASS_DECLARATION( idTarget, idTarget_LevelTrigger )
// [EN] Bind EV_Activate to idTarget_LevelTrigger::Event_Activate. / [RU] Привязать EV_Activate к idTarget_LevelTrigger::Event_Activate.
EVENT( EV_Activate,	idTarget_LevelTrigger::Event_Activate )
// [EN] End idTarget_LevelTrigger class declaration. / [RU] Конец объявления класса idTarget_LevelTrigger.
END_CLASS

/*
================
idTarget_LevelTrigger::Event_Activate
================
*/
/*
================
[EN] idTarget_LevelTrigger::Event_Activate: for every client slot with an
     entity casts to idPlayer and calls
     player->SetLevelTrigger(spawnarg "levelName", spawnarg "triggerName").
     Stores map script trigger names on the player so the next level or script
     can know which triggers fired; used for cross-level script state.
[RU] idTarget_LevelTrigger::Event_Activate: для каждого слота клиента с
     сущностью приводит её к idPlayer и вызывает
     player->SetLevelTrigger(spawnarg "levelName", spawnarg "triggerName").
     Сохраняет имена триггеров скрипта карты на игроке, чтобы следующий уровень
     или скрипт знал, какие триггеры сработали; используется для межкартового
     состояния скриптов.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_LevelTrigger::Event_Activate( idEntity *activator ) {
	// [EN] Loop over all client slots. / [RU] Цикл по слотам клиентов.
	for( int i = 0; i < gameLocal.numClients; i++ ) {
		// [EN] Client entity exists? / [RU] Сущность клиента есть?
		if ( gameLocal.entities[ i ] ) {
			// [EN] Cast client entity to player. / [RU] Привести сущность клиента к игроку.
			idPlayer *player = static_cast< idPlayer* >( gameLocal.entities[i] );
			// [EN] Set levelName/triggerName trigger state on player. / [RU] Задать игроку имена levelName/triggerName.
			player->SetLevelTrigger( spawnArgs.GetString( "levelName" ), spawnArgs.GetString( "triggerName" ) );
		}
	}
}


/*
===============================================================================

idTarget_EnableStamina

===============================================================================
*/

// [EN] Register idTarget_EnableStamina class (toggles player stamina cvar). / [RU] Регистрация класса idTarget_EnableStamina (переключает cvar выносливости игрока).
CLASS_DECLARATION( idTarget, idTarget_EnableStamina )
// [EN] Bind EV_Activate to idTarget_EnableStamina::Event_Activate. / [RU] Привязать EV_Activate к idTarget_EnableStamina::Event_Activate.
EVENT( EV_Activate,	idTarget_EnableStamina::Event_Activate )
// [EN] End idTarget_EnableStamina class declaration. / [RU] Конец объявления класса idTarget_EnableStamina.
END_CLASS

/*
================
idTarget_EnableStamina::Event_Activate
================
*/
/*
================
[EN] idTarget_EnableStamina::Event_Activate: loops over all client slots;
     for each existing client casts to idPlayer. If spawnarg "enable" is true,
     sets global physics cvar pm_stamina to player's spawnarg "pm_stamina"
     (restores stamina capacity); else sets pm_stamina to 0.0 (disables
     stamina drain/limit for scripted sequences). Stock code uses a global cvar
     per call inside loop.
[RU] idTarget_EnableStamina::Event_Activate: обходит все слоты клиентов; для
     существующего клиента приводит сущность к idPlayer. Если spawnarg "enable"
     истинен, ставит глобальный физический cvar pm_stamina в значение spawnarg
     игрока "pm_stamina" (восстанавливает запас выносливости); иначе ставит
     pm_stamina в 0.0 (отключает расход/ограничение выносливости для скриптовых
     сцен). В оригинале используется глобальный cvar на каждый вызов в цикле.
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_EnableStamina::Event_Activate( idEntity *activator ) {
	// [EN] Loop over all client slots. / [RU] Цикл по слотам клиентов.
	for( int i = 0; i < gameLocal.numClients; i++ ) {
		// [EN] Client entity exists? / [RU] Сущность клиента есть?
		if ( gameLocal.entities[ i ] ) {
			// [EN] Cast client entity to player. / [RU] Привести сущность клиента к игроку.
			idPlayer *player = static_cast< idPlayer* >( gameLocal.entities[i] );
			// [EN] Enable stamina? / [RU] Включить выносливость?
			if ( spawnArgs.GetBool( "enable" ) ) {
				// [EN] Set pm_stamina cvar to player's pm_stamina spawnarg value. / [RU] Задать cvar pm_stamina из spawnarg pm_stamina игрока.
				pm_stamina.SetFloat( player->spawnArgs.GetFloat( "pm_stamina" ) );
			// [EN] Disable stamina. / [RU] Отключить выносливость.
			} else {
				// [EN] Set pm_stamina cvar to 0.0. / [RU] Задать cvar pm_stamina = 0.0.
				pm_stamina.SetFloat( 0.0f );
			}
		}
	}
}

/*
===============================================================================

idTarget_FadeSoundClass

===============================================================================
*/

// [EN] Event EV_RestoreVolume: restores sound class volume after fadeDuration. / [RU] Событие EV_RestoreVolume: возвращает громкость класса звука после fadeDuration.
const idEventDef EV_RestoreVolume( "<RestoreVolume>" );
// [EN] Register idTarget_FadeSoundClass class (fades a sound class volume). / [RU] Регистрация класса idTarget_FadeSoundClass (плавно меняет громкость класса звука).
CLASS_DECLARATION( idTarget, idTarget_FadeSoundClass )
// [EN] Bind EV_Activate to idTarget_FadeSoundClass::Event_Activate. / [RU] Привязать EV_Activate к idTarget_FadeSoundClass::Event_Activate.
EVENT( EV_Activate,	idTarget_FadeSoundClass::Event_Activate )
// [EN] Bind EV_RestoreVolume to idTarget_FadeSoundClass::Event_RestoreVolume. / [RU] Привязать EV_RestoreVolume к idTarget_FadeSoundClass::Event_RestoreVolume.
EVENT( EV_RestoreVolume, idTarget_FadeSoundClass::Event_RestoreVolume )
// [EN] End idTarget_FadeSoundClass class declaration. / [RU] Конец объявления класса idTarget_FadeSoundClass.
END_CLASS

/*
================
idTarget_FadeSoundClass::Event_Activate
================
*/
/*
================
[EN] idTarget_FadeSoundClass::Event_Activate: reads spawnargs fadeTime,
     fadeDB, fadeDuration and fadeClass. If fadeTime is nonzero, calls
     gameSoundWorld->FadeSoundClasses(fadeClass, fadeIn ? fadeDB : 0.0f -
     fadeDB, fadeTime): fadeIn true raises/targets +fadeDB, false lowers by
     fadeDB. If fadeDuration is nonzero, schedules EV_RestoreVolume after
     fadeDuration seconds to restore volume. Used for scripted muffling of
     ambient/music/voice classes (e.g. underwater/hell transitions).
[RU] idTarget_FadeSoundClass::Event_Activate: читает spawnargs fadeTime,
     fadeDB, fadeDuration и fadeClass. При ненулевом fadeTime вызывает
     gameSoundWorld->FadeSoundClasses(fadeClass, fadeIn ? fadeDB : 0.0f - fadeDB,
     fadeTime): fadeIn=true поднимает/целится в +fadeDB, false опускает на
     fadeDB. При ненулевом fadeDuration планирует EV_RestoreVolume через
     fadeDuration секунд. Используется для скриптового приглушения
     эмбиента/музыки/голоса (под водой, адские переходы).
@param activator [EN] Entity that activated this target (unused) / [RU] Сущность, активировавшая target (не используется)
================
*/
void idTarget_FadeSoundClass::Event_Activate( idEntity *activator ) {
	// [EN] Local fade time in seconds. / [RU] Локальное время затухания в секундах.
	float fadeTime = spawnArgs.GetFloat( "fadeTime" );
	// [EN] Local volume delta in dB. / [RU] Локальная дельта громкости в дБ.
	float fadeDB = spawnArgs.GetFloat( "fadeDB" );
	// [EN] Local delay before restore in seconds. / [RU] Локальная задержка восстановления в секундах.
	float fadeDuration = spawnArgs.GetFloat( "fadeDuration" );
	// [EN] Local sound class index to fade. / [RU] Локальный индекс класса звука.
	int fadeClass = spawnArgs.GetInt( "fadeClass" );
	// [EN] Existing comment translated: start any sound fading now. / [RU] Перевод комментария: запустить затухание звука сейчас.
	// start any sound fading now
	// [EN] Fade time nonzero? / [RU] Время затухания ненулевое?
	if ( fadeTime ) {
		// [EN] Fade class to +fadeDB (fadeIn) or -fadeDB (fadeOut) over fadeTime. / [RU] Изменить класс до +fadeDB (fadeIn) или -fadeDB (fadeOut) за fadeTime.
		gameSoundWorld->FadeSoundClasses( fadeClass, spawnArgs.GetBool( "fadeIn" ) ? fadeDB : 0.0f - fadeDB, fadeTime );
		// [EN] Restore delay configured? / [RU] Задержка восстановления задана?
		if ( fadeDuration ) {
			// [EN] Schedule EV_RestoreVolume after fadeDuration seconds. / [RU] Запланировать EV_RestoreVolume через fadeDuration секунд.
			PostEventSec( &EV_RestoreVolume, fadeDuration );
		}
	}
}

/*
================
idTarget_FadeSoundClass::Event_RestoreVolume
================
*/
/*
================
[EN] idTarget_FadeSoundClass::Event_RestoreVolume: reads fadeTime, fadeDB and
     fadeClass, then calls gameSoundWorld->FadeSoundClasses(0, fadeDB,
     fadeTime). Stock quirks: reads fadeClass but restores hardcoded class 0,
     and always targets +fadeDB regardless of fadeIn. Existing inline comment
     "restore volume" translated below. Brings faded sound back after scripted
     effect.
[RU] idTarget_FadeSoundClass::Event_RestoreVolume: читает fadeTime, fadeDB и
     fadeClass, затем вызывает gameSoundWorld->FadeSoundClasses(0, fadeDB,
     fadeTime). Особенности оригинала: fadeClass читается, но восстанавливается
     жёстко заданный класс 0; всегда цель +fadeDB независимо от fadeIn.
     Встроенный комментарий «restore volume» переведён ниже. Возвращает звук
     после скриптового эффекта.
================
*/
void idTarget_FadeSoundClass::Event_RestoreVolume() {
	// [EN] Read fade time in seconds. / [RU] Прочитать время затухания в секундах.
	float fadeTime = spawnArgs.GetFloat( "fadeTime" );
	// [EN] Read fade volume delta in dB. / [RU] Прочитать дельту громкости в дБ.
	float fadeDB = spawnArgs.GetFloat( "fadeDB" );
	// [EN] Read sound class index (stock quirk: unused below, restore hardcodes 0). / [RU] Прочитать индекс класса звука (особенность: ниже не используется, восстановление всегда для 0).
	int fadeClass = spawnArgs.GetInt( "fadeClass" );
	// [EN] Existing comment translated: restore volume. / [RU] Перевод комментария: восстановить громкость.
	// restore volume
	// [EN] Fade sound class 0 back to +fadeDB over fadeTime. / [RU] Вернуть класс звука 0 к +fadeDB за fadeTime.
	gameSoundWorld->FadeSoundClasses( 0, fadeDB, fadeTime );
}

