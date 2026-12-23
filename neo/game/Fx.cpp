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

#include "../idlib/precompiled.h"
#pragma hdrstop

#include "Game_local.h"

/*
===============================================================================

	idEntityFx

===============================================================================
*/

/*
===============================================================================

	[EN] File overview (Fx.cpp): implements idEntityFx, the map entity that plays
	     a scripted special effect described by an idDeclFX declaration (.fx file,
	     spawnarg "fx"), and idTeleporter, its tiny subclass that teleports the
	     activating entity. Each effect is a list of single actions (light, sound,
	     decal, shake, model/particle/attached entity, projectile launch); Setup()
	     builds one runtime idFXLocalAction per action, Start() arms playback, and
	     Think() -> Run(gameLocal.time) creates/advances renderer lights and
	     entities, sounds, shakes and decals according to per-action delay,
	     duration, fade, sibling and fire links. Multiplayer clients learn about
	     running effects from network snapshots (ReadFromSnapshot).
	     Terms: effect/FX declaration = .fx resource parsed by declManager
	     (DECL_FX); renderer entity/light = renderEntity_t/renderLight_t sent to
	     gameRenderWorld via Add*Def/Update*Def/Free*Def; entityDef = named entity
	     template in .def files; spawnargs = key/value settings of a map entity;
	     snapshot = network state packet; cvar = console variable (g_skipFX disables
	     all effects); joint = named bone/attachment point of a model; script
	     thread / event = named message dispatched through EVENT tables and
	     PostEvent*; DECL_FX/index remapping = network-safe declaration numbering.

	[RU] Обзор файла (Fx.cpp): реализует idEntityFx — сущность карты, которая
	     проигрывает заданный спецэффект из объявления idDeclFX (.fx-файл,
	     spawnarg "fx"), и idTeleporter — её маленький наследник, телепортирующий
	     активировавшую сущность. Эффект — список отдельных действий (свет, звук,
	     декаль, тряска, модель/частицы/прикреплённая сущность, запуск снаряда);
	     Setup() создаёт рабочее состояние idFXLocalAction на действие, Start()
	     взводит воспроизведение, а Think() -> Run(gameLocal.time) создаёт и
	     продвигает света и сущности рендерера, звуки, тряску и декали согласно
	     задержке, длительности, затуханию, связям sibling и fire. Клиенты
	     мультиплеера узнают о работающих эффектах из сетевых снапшотов
	     (ReadFromSnapshot).
	     Термины: объявление эффекта (FX) — ресурс .fx, разбираемый declManager
	     (DECL_FX); сущность/свет рендерера — renderEntity_t/renderLight_t,
	     передаваемые в gameRenderWorld через Add*Def/Update*Def/Free*Def;
	     entityDef — именованный шаблон сущности в .def-файлах; spawnargs — пары
	     «ключ-значение» сущности на карте; снапшот — пакет сетевого состояния;
	     cvar — консольная переменная (g_skipFX отключает все эффекты); joint —
	     именованная кость/точка крепления модели; скриптовый поток / событие —
	     именованное сообщение, рассылаемое таблицами EVENT и PostEvent*;
	     переназначение индексов DECL_FX — сетевая нумерация объявлений.

===============================================================================
*/
/* [EN] EV_Fx_KillFx: event definition "_killfx" with no parameters; posted by Event_Trigger after the effect duration to clean up the effect (handled by Event_ClearFx).
   [RU] EV_Fx_KillFx: определение события "_killfx" без параметров; отправляется из Event_Trigger по истечении длительности эффекта для очистки (обрабатывается Event_ClearFx). */
const idEventDef EV_Fx_KillFx( "_killfx" );
/* [EN] EV_Fx_Action: event definition "_fxAction" with one entity argument ("e" is the event argument format string: e = entity). The base idEntityFx does not handle it; subclasses override the FX action (idTeleporter teleports the activator). Translation of the original note above: implemented by subclasses.
   [RU] EV_Fx_Action: определение события "_fxAction" с одним аргументом-сущностью ("e" — строка формата аргументов события: e = entity). Базовый idEntityFx его не обрабатывает; наследники переопределяют FX-действие (idTeleporter телепортирует активатор). Перевод исходного комментария выше: реализуется наследниками. */
const idEventDef EV_Fx_Action( "_fxAction", "e" );		// implemented by subclasses

/*
================
[EN] CLASS_DECLARATION: registers idEntityFx (derived from idEntity) and maps its events: EV_Activate (standard activation from triggers/scripts) -> Event_Trigger and EV_Fx_KillFx -> Event_ClearFx.
[RU] CLASS_DECLARATION: регистрирует idEntityFx (наследник idEntity) и привязывает события: EV_Activate (стандартная активация от триггеров/скриптов) -> Event_Trigger и EV_Fx_KillFx -> Event_ClearFx.
================
*/
CLASS_DECLARATION( idEntity, idEntityFx )
EVENT( EV_Activate,	   	idEntityFx::Event_Trigger )
EVENT( EV_Fx_KillFx,	idEntityFx::Event_ClearFx )
END_CLASS


/*
================
idEntityFx::Save
================
*/
/*
================
[EN] idEntityFx::Save: writes the effect state to a savegame: started time, nextTriggerTime, the idDeclFX declaration reference, systemName, action count, and for each runtime action existence flags plus renderLight/renderEntity descriptions (only when their renderer handles are valid), delay, start time and the one-shot flags (soundStarted, shakeStarted, decalDropped, launched). Renderer handles themselves are not stored; Restore() re-adds the saved definitions to get new handles.
     @param savefile [EN] savegame writer provided by the engine.
                     [RU] объект записи сохранения, переданный движком.
[RU] idEntityFx::Save: записывает состояние эффекта в сохранение: время started, nextTriggerTime, ссылку на объявление idDeclFX, systemName, число действий и для каждого рабочего действия флаги наличия и описания renderLight/renderEntity (только если дескрипторы рендерера валидны), delay, время start и флаги однократного срабатывания (soundStarted, shakeStarted, decalDropped, launched). Сами дескрипторы рендерера не сохраняются; Restore() заново добавляет описания в рендерер и получает новые дескрипторы.
================
*/
void idEntityFx::Save( idSaveGame *savefile ) const {
	// [EN] i: loop counter over actions[] entries.
	// [RU] i: счётчик цикла по элементам actions[].
	int i;

	savefile->WriteInt( started );
	savefile->WriteInt( nextTriggerTime );
	savefile->WriteFX( fxEffect );
	savefile->WriteString( systemName );

	savefile->WriteInt( actions.Num() );

	// [EN] Save protocol per action: first a bool "has light" and (if true) the renderLight; then a bool "has model" and (if true) the renderEntity. A handle of -1 means the action currently owns no renderer object.
	// [RU] Протокол сохранения на действие: сначала bool «есть свет» и (если true) renderLight; затем bool «есть модель» и (если true) renderEntity. Дескриптор -1 означает, что у действия сейчас нет объекта рендерера.
	for ( i = 0; i < actions.Num(); i++ ) {

		if ( actions[i].lightDefHandle >= 0 ) {
			savefile->WriteBool( true );
			savefile->WriteRenderLight( actions[i].renderLight );
		} else {
			savefile->WriteBool( false );
		}

		if ( actions[i].modelDefHandle >= 0 ) {
			savefile->WriteBool( true );
			savefile->WriteRenderEntity( actions[i].renderEntity );
		} else {
			savefile->WriteBool( false );
		}

		savefile->WriteFloat( actions[i].delay );
		savefile->WriteInt( actions[i].start );
		savefile->WriteBool( actions[i].soundStarted );
		savefile->WriteBool( actions[i].shakeStarted );
		savefile->WriteBool( actions[i].decalDropped );
		savefile->WriteBool( actions[i].launched );
	}
}

/*
================
idEntityFx::Restore
================
*/
/*
================
[EN] idEntityFx::Restore: reads back state written by Save(). Resizes actions[] to the saved count, recreates renderer lights/entities (AddLightDef/AddEntityDef) to obtain fresh handles (or zeroes the structs and stores -1 when they were absent), resets particleSystem to -1 so the FX can regenerate it, and reads delay, start time and all one-shot flags.
     @param savefile [EN] savegame reader provided by the engine.
                     [RU] объект чтения сохранения, переданный движком.
[RU] idEntityFx::Restore: читает состояние, записанное Save(). Приводит actions[] к сохранённому числу, заново создаёт света/сущности рендерера (AddLightDef/AddEntityDef), получая новые дескрипторы (или обнуляет структуры и ставит -1, если их не было), сбрасывает particleSystem в -1, чтобы эффект мог пересоздать систему частиц, и читает delay, время start и все флаги однократного срабатывания.
================
*/
void idEntityFx::Restore( idRestoreGame *savefile ) {
	// [EN] i: loop counter; num: number of saved actions read from the file; hasObject: temporary bool telling whether a light/model description follows.
	// [RU] i: счётчик цикла; num: прочитанное из файла число сохранённых действий; hasObject: временный bool, указывающий, следует ли описание света/модели.
	int i;
	int num;
	bool hasObject;

	savefile->ReadInt( started );
	savefile->ReadInt( nextTriggerTime );
	savefile->ReadFX( fxEffect );
	savefile->ReadString( systemName );

	savefile->ReadInt( num );

	actions.SetNum( num );
	for ( i = 0; i < num; i++ ) {

		savefile->ReadBool( hasObject );
		if ( hasObject ) {
			savefile->ReadRenderLight( actions[i].renderLight );
			actions[i].lightDefHandle = gameRenderWorld->AddLightDef( &actions[i].renderLight );
		} else {
			memset( &actions[i].renderLight, 0, sizeof( renderLight_t ) );
			actions[i].lightDefHandle = -1;
		}

		savefile->ReadBool( hasObject );
		if ( hasObject ) {
			savefile->ReadRenderEntity( actions[i].renderEntity );
			actions[i].modelDefHandle = gameRenderWorld->AddEntityDef( &actions[i].renderEntity );
		} else {
			memset( &actions[i].renderEntity, 0, sizeof( renderEntity_t ) );
			actions[i].modelDefHandle = -1;
		}

		savefile->ReadFloat( actions[i].delay );

		// [EN] Translation of the original note above: let the FX regenerate the particleSystem. The cached particle system id is not saved in a meaningful way, so it is reset to -1.
		// [RU] Перевод исходного комментария выше: дать эффекту пересоздать particleSystem. Идентификатор системы частиц не сохраняется осмысленно, поэтому сбрасывается в -1.
		// let the FX regenerate the particleSystem
		actions[i].particleSystem = -1;

		savefile->ReadInt( actions[i].start );
		savefile->ReadBool( actions[i].soundStarted );
		savefile->ReadBool( actions[i].shakeStarted );
		savefile->ReadBool( actions[i].decalDropped );
		savefile->ReadBool( actions[i].launched );
	}
}

/*
================
idEntityFx::Setup
================
*/
/*
================
[EN] idEntityFx::Setup: prepares the runtime actions for an effect declaration name. Returns immediately if the effect is already started (started >= 0), or on a multiplayer client when fx is empty (early client Spawn without info waits for ReadFromSnapshot). Stores systemName, sets started = 0, finds the DECL_FX declaration, ensures actions[] has one entry per declaration event, and for each action picks its delay (random value between random1 and random2 when either is set, otherwise fxaction.delay) and initializes start/handles/particleSystem to -1 and one-shot flags to false.
     @param fx [EN] name of the FX declaration to load; may be empty on a client (deferred until snapshot).
               [RU] имя объявления FX для загрузки; на клиенте может быть пустым (откладывается до снапшота).
[RU] idEntityFx::Setup: готовит рабочие действия по имени объявления эффекта. Сразу выходит, если эффект уже запущен (started >= 0), или на клиенте мультиплеера при пустом fx (ранний Spawn клиента без информации ждёт ReadFromSnapshot). Сохраняет systemName, ставит started = 0, находит объявление DECL_FX, обеспечивает в actions[] по элементу на событие объявления и для каждого действия выбирает delay (случайное между random1 и random2, если они заданы, иначе fxaction.delay) и инициализирует start/дескрипторы/particleSystem в -1, а флаги однократного срабатывания в false.
================
*/
void idEntityFx::Setup( const char *fx ) {

	// [EN] Translation of the original note on the return line: already started (started == -1 means not set up; >= 0 means Setup already ran for this loading cycle).
	// [RU] Перевод исходного комментария на строке возврата: уже запущено (started == -1 — не подготовлено; >= 0 — Setup уже выполнялся для этого цикла загрузки).
	if ( started >= 0 ) {
		return;					// already started
	}

	// [EN] Translation of the original note above: early during MP Spawn() with no information, wait until ReadFromSnapshot() fills in the effect. In multiplayer the client spawns entities before the server snapshot arrives, so the fx name is still empty.
	// [RU] Перевод исходного комментария выше: ранний Spawn() в мультиплеере без информации — ждём, пока ReadFromSnapshot() не заполнит эффект. В мультиплеере клиент создаёт сущности до прихода снапшота сервера, поэтому имя fx ещё пустое.
	// early during MP Spawn() with no information. wait till we ReadFromSnapshot for more
	if ( gameLocal.isClient && ( !fx || fx[0] == '\0' ) ) {
		return;
	}

	// [EN] systemName: name of the loaded FX declaration; started = 0 means "prepared, not yet playing" (Start() sets the real start time).
	// [RU] systemName: имя загруженного объявления FX; started = 0 означает «подготовлено, но ещё не играет» (Start() ставит реальное время начала).
	systemName = fx;
	started = 0;

	// [EN] fxEffect: declaration pointer owned by declManager (not freed here); FindType returns NULL if no declaration with that name exists, in which case actions stay empty and the effect does nothing.
	// [RU] fxEffect: указатель на объявление, принадлежащее declManager (здесь не освобождается); FindType вернёт NULL, если объявления с таким именем нет — тогда actions остаётся пустым и эффект ничего не делает.
	fxEffect = static_cast<const idDeclFX *>( declManager->FindType( DECL_FX, systemName.c_str() ) );

	if ( fxEffect ) {
		// [EN] localAction: zeroed template value used by AssureSize to fill newly added action slots; start = 0 initially but overwritten with -1 below.
		// [RU] localAction: обнулённый шаблон для AssureSize, которым заполняются новые слоты действий; изначально start = 0, но ниже перезаписывается на -1.
		idFXLocalAction localAction;

		memset( &localAction, 0, sizeof( idFXLocalAction ) );

		actions.AssureSize( fxEffect->events.Num(), localAction );

		// [EN] For every event in the declaration, copy the matching runtime action: delay is either a random value in [random1, random2] (RandomFloat returns 0..1) or the fixed fxaction.delay; all one-shot flags start false and renderer handles start at -1 (not created yet).
		// [RU] Для каждого события объявления заполняем соответствующее рабочее действие: delay — либо случайное значение из [random1, random2] (RandomFloat возвращает 0..1), либо фиксированный fxaction.delay; все флаги однократного срабатывания начинают с false, дескрипторы рендерера — с -1 (ещё не созданы).
		for( int i = 0; i<fxEffect->events.Num(); i++ ) {
			const idFXSingleAction& fxaction = fxEffect->events[i];

			idFXLocalAction& laction = actions[i];
			if ( fxaction.random1 || fxaction.random2 ) {
				laction.delay = fxaction.random1 + gameLocal.random.RandomFloat() * ( fxaction.random2 - fxaction.random1 );
			} else {
				laction.delay = fxaction.delay;
			}
			laction.start = -1;
			laction.lightDefHandle = -1;
			laction.modelDefHandle = -1;
			laction.particleSystem = -1;
			laction.shakeStarted = false;
			laction.decalDropped = false;
			laction.launched = false;
		}
	}
}

/*
================
idEntityFx::EffectName
================
*/
/*
================
[EN] idEntityFx::EffectName: returns the name of the currently loaded FX declaration.
     @return [EN] declaration name owned by declManager, or NULL when fxEffect is not loaded.
             [RU] имя объявления, принадлежащее declManager, или NULL, если fxEffect не загружен.
[RU] idEntityFx::EffectName: возвращает имя загруженного объявления FX.
================
*/
const char *idEntityFx::EffectName( void ) {
	return fxEffect ? fxEffect->GetName() : NULL;
}

/*
================
idEntityFx::Joint
================
*/
/*
================
[EN] idEntityFx::Joint: returns the model joint name stored in the loaded FX declaration (used by StartFx to attach the effect to a bone), or NULL when no effect is loaded.
     @return [EN] joint name string owned by the declaration, or NULL.
             [RU] строка имени сустава, принадлежащая объявлению, или NULL.
[RU] idEntityFx::Joint: возвращает имя сустава модели из объявления FX (используется в StartFx для прикрепления эффекта к кости) или NULL, если эффект не загружен.
================
*/
const char *idEntityFx::Joint( void ) {
	return fxEffect ? fxEffect->joint.c_str() : NULL;
}

/*
================
idEntityFx::CleanUp
================
*/
/*
================
[EN] idEntityFx::CleanUp: frees renderer resources of all actions of the loaded effect. Does nothing if fxEffect is NULL; otherwise calls CleanUpSingleAction() for every event/action pair.
[RU] idEntityFx::CleanUp: освобождает ресурсы рендерера всех действий загруженного эффекта. Ничего не делает при fxEffect == NULL; иначе вызывает CleanUpSingleAction() для каждой пары событие/действие.
================
*/
void idEntityFx::CleanUp( void ) {
	if ( !fxEffect ) {
		return;
	}
	for( int i = 0; i < fxEffect->events.Num(); i++ ) {
		const idFXSingleAction& fxaction = fxEffect->events[i];
		idFXLocalAction& laction = actions[i];
		CleanUpSingleAction( fxaction, laction );		
	}
}

/*
================
idEntityFx::CleanUpSingleAction
================
*/
/*
================
[EN] idEntityFx::CleanUpSingleAction: releases the renderer objects owned by one action. A light def is freed only for a standalone light action (fxaction.sibling == -1 and fxaction.type != FX_ATTACHLIGHT), because sibling/attached actions just point at another action's handle; the same rule applies to a model def (sibling == -1 and type != FX_ATTACHENTITY). Handles are reset to -1 and laction.start is always set to -1 (action inactive).
     @param fxaction [EN] static action description from the FX declaration (its sibling and type decide ownership).
                     [RU] статическое описание действия из объявления FX (sibling и type определяют владение).
     @param laction [EN] runtime action state whose handles are freed and start is cleared.
                    [RU] рабочее состояние действия, чьи дескрипторы освобождаются, а start сбрасывается.
[RU] idEntityFx::CleanUpSingleAction: освобождает объекты рендерера, принадлежащие одному действию. Свет освобождается только у самостоятельного действия-света (fxaction.sibling == -1 и fxaction.type != FX_ATTACHLIGHT), так как связанные/прикреплённые действия лишь ссылаются на дескриптор другого действия; то же правило для модели (sibling == -1 и type != FX_ATTACHENTITY). Дескрипторы сбрасываются в -1, а laction.start всегда ставится в -1 (действие неактивно).
================
*/
void idEntityFx::CleanUpSingleAction( const idFXSingleAction& fxaction, idFXLocalAction& laction ) {
	if ( laction.lightDefHandle != -1 && fxaction.sibling == -1 && fxaction.type != FX_ATTACHLIGHT ) {
		gameRenderWorld->FreeLightDef( laction.lightDefHandle );
		laction.lightDefHandle = -1;
	}
	if ( laction.modelDefHandle != -1 && fxaction.sibling == -1 && fxaction.type != FX_ATTACHENTITY ) {
		gameRenderWorld->FreeEntityDef( laction.modelDefHandle );
		laction.modelDefHandle = -1;
	}
	laction.start = -1;
}

/*
================
idEntityFx::Start
================
*/
/*
================
[EN] idEntityFx::Start: starts (or restarts) playback at the given game time. Does nothing without a loaded fxEffect. Sets started = time and for every runtime action sets start = time, clears sound/shake/decal/launch one-shot flags and resets particleSystem to -1; the per-action delay stays as computed by Setup() or by a restart.
     @param time [EN] game time in milliseconds at which the effect begins (usually gameLocal.time).
                 [RU] игровое время в миллисекундах, с которого начинается эффект (обычно gameLocal.time).
[RU] idEntityFx::Start: запускает (или перезапускает) воспроизведение в заданное игровое время. Без загруженного fxEffect ничего не делает. Ставит started = time и для каждого рабочего действия start = time, сбрасывает флаги звука/тряски/декали/запуска и particleSystem в -1; задержка delay остаётся такой, как её вычислил Setup() или перезапуск.
================
*/
void idEntityFx::Start( int time ) {
	if ( !fxEffect ) {
		return;
	}
	started = time;
	for( int i = 0; i < fxEffect->events.Num(); i++ ) {
		idFXLocalAction& laction = actions[i];
		laction.start = time;
		laction.soundStarted = false;
		laction.shakeStarted = false;
		laction.particleSystem = -1;
		laction.decalDropped = false;
		laction.launched = false;
	}
}

/*
================
idEntityFx::Stop
================
*/
/*
================
[EN] idEntityFx::Stop: stops the effect: CleanUp() frees renderer lights/models of all actions (and sets their start = -1), then started = -1 marks the effect as inactive so a later trigger can run Setup() again.
[RU] idEntityFx::Stop: останавливает эффект: CleanUp() освобождает света/модели всех действий (и ставит их start = -1), затем started = -1 помечает эффект как неактивный, чтобы следующий триггер мог снова выполнить Setup().
================
*/
void idEntityFx::Stop( void ) {
	CleanUp();
	started = -1;
}

/*
================
idEntityFx::Duration
================
*/
/*
================
[EN] idEntityFx::Duration: computes the total effect length in milliseconds as the maximum over all events of (fxaction.delay + fxaction.duration) * 1000.0f converted to int (fractional milliseconds are truncated by the cast). Used to schedule EV_Fx_KillFx. Original quirk: the return type is written as "const int" (top-level const on a return type is meaningless).
     @return [EN] effect duration in milliseconds; 0 when no declaration is loaded.
             [RU] длительность эффекта в миллисекундах; 0, если объявление не загружено.
[RU] idEntityFx::Duration: вычисляет полную длительность эффекта в миллисекундах как максимум по всем событиям (fxaction.delay + fxaction.duration) * 1000.0f с приведением к int (дробные миллисекунды отбрасываются). Используется для планирования EV_Fx_KillFx. Особенность оригинала: тип возврата записан как "const int" (верхнеуровневый const у возвращаемого значения ничего не значит).
================
*/
const int idEntityFx::Duration( void ) {
	// [EN] max: largest event length found so far in milliseconds (0 initially); d: length of the current event in milliseconds (delay and duration are in seconds).
	// [RU] max: наибольшая найденная длительность события в миллисекундах (сначала 0); d: длительность текущего события в миллисекундах (delay и duration заданы в секундах).
	int max = 0;

	if ( !fxEffect ) {
		return max;
	}
	for( int i = 0; i < fxEffect->events.Num(); i++ ) {
		const idFXSingleAction& fxaction = fxEffect->events[i];
		int d = ( fxaction.delay + fxaction.duration ) * 1000.0f;
		if ( d > max ) {
			max = d;
		}
	}

	return max;
}


/*
================
idEntityFx::Done
================
*/
/*
================
[EN] idEntityFx::Done: reports whether the effect has finished: true when playback was started (started > 0, so the 0 "prepared" state counts as not started) and gameLocal.time > started + Duration(). Original quirk: return type is written as "const bool".
     @return [EN] true if the effect started and its full duration has elapsed; false otherwise.
             [RU] true, если эффект запущен и его полная длительность истекла; иначе false.
[RU] idEntityFx::Done: сообщает, завершён ли эффект: true, когда воспроизведение начато (started > 0, то есть состояние 0 «подготовлено» считается незапущенным) и gameLocal.time > started + Duration(). Особенность оригинала: тип возврата записан как "const bool".
================
*/
const bool idEntityFx::Done() {
	if (started > 0 && gameLocal.time > started + Duration()) {
		return true;
	}
	return false;
}

/*
================
idEntityFx::ApplyFade
================
*/
/*
================
[EN] idEntityFx::ApplyFade: animates fade-in or fade-out for a light/model action. If fxaction has fadeInTime or fadeOutTime, computes fadePct = (time - actualStart) / (1000 * (fadeInTime if non-zero else fadeOutTime)), capped at 1.0 (no lower cap in original). For a model (modelDefHandle != -1) it writes fadePct or 1 - fadePct into shaderParms RED/GREEN/BLUE of renderEntity and calls UpdateEntityDef; for a light (lightDefHandle != -1) it writes fxaction.lightColor * (fadePct or 1 - fadePct) into renderLight shaderParms RGB and calls UpdateLightDef. Fade-in goes 0 -> 1, fade-out goes 1 -> 0.
     @param fxaction [EN] static action description supplying fade times and light color.
                     [RU] статическое описание действия с временами затухания и цветом света.
     @param laction [EN] runtime action state holding renderEntity/renderLight descriptions.
                    [RU] рабочее состояние действия с описаниями renderEntity/renderLight.
     @param time [EN] current game time in milliseconds.
                 [RU] текущее игровое время в миллисекундах.
     @param actualStart [EN] action start time in milliseconds including its delay.
                        [RU] время старта действия в миллисекундах с учётом задержки.
[RU] idEntityFx::ApplyFade: анимирует плавное появление/исчезновение для действия света/модели. Если задан fadeInTime или fadeOutTime, вычисляет fadePct = (time - actualStart) / (1000 * (fadeInTime если не ноль, иначе fadeOutTime)) с ограничением сверху 1.0 (нижнего ограничения в оригинале нет). Для модели (modelDefHandle != -1) пишет fadePct или 1 - fadePct в shaderParms RED/GREEN/BLUE у renderEntity и вызывает UpdateEntityDef; для света (lightDefHandle != -1) пишет fxaction.lightColor * (fadePct или 1 - fadePct) в shaderParms RGB у renderLight и вызывает UpdateLightDef. Появление идёт 0 -> 1, исчезновение 1 -> 0.
================
*/
void idEntityFx::ApplyFade( const idFXSingleAction& fxaction, idFXLocalAction& laction, const int time, const int actualStart ) {
	if ( fxaction.fadeInTime || fxaction.fadeOutTime ) {
		float fadePct = (float)( time - actualStart ) / ( 1000.0f * ( ( fxaction.fadeInTime != 0 ) ? fxaction.fadeInTime : fxaction.fadeOutTime ) );
		if (fadePct > 1.0) {
			fadePct = 1.0;
		}
		if ( laction.modelDefHandle != -1 ) {
			laction.renderEntity.shaderParms[SHADERPARM_RED] = (fxaction.fadeInTime) ? fadePct : 1.0f - fadePct;
			laction.renderEntity.shaderParms[SHADERPARM_GREEN] = (fxaction.fadeInTime) ? fadePct : 1.0f - fadePct;
			laction.renderEntity.shaderParms[SHADERPARM_BLUE] = (fxaction.fadeInTime) ? fadePct : 1.0f - fadePct;
	
			gameRenderWorld->UpdateEntityDef( laction.modelDefHandle, &laction.renderEntity );
		}
		if ( laction.lightDefHandle != -1 ) {
			laction.renderLight.shaderParms[SHADERPARM_RED] = fxaction.lightColor.x * ( (fxaction.fadeInTime) ? fadePct : 1.0f - fadePct );
			laction.renderLight.shaderParms[SHADERPARM_GREEN] = fxaction.lightColor.y * ( (fxaction.fadeInTime) ? fadePct : 1.0f - fadePct );
			laction.renderLight.shaderParms[SHADERPARM_BLUE] = fxaction.lightColor.z * ( (fxaction.fadeInTime) ? fadePct : 1.0f - fadePct );

			gameRenderWorld->UpdateLightDef( laction.lightDefHandle, &laction.renderLight );
		}
	}
}

/*
================
idEntityFx::Run
================
*/
/*
================
[EN] idEntityFx::Run: advances all runtime actions to game time time. For each action with start != -1: skips it while time < start + delay*1000; computes actualStart = start + delay*1000 and pct = (time - actualStart) / (1000 * fxaction.duration). If pct >= 1 the action is finished: start = -1 and, when fxaction.restart is set, a new delay (random or fixed) is chosen and start = time. Otherwise actions whose name is listed in fxaction.fire get delay = 0 (started on the next frame), the owning target action is chosen (own laction when sibling == -1, else the sibling action), and its type is executed: FX_LIGHT creates a render light (FX_ATTACHLIGHT reuses a sibling's), FX_SOUND plays a sound shader once and attaches it to lights, FX_DECAL projects one decal, FX_SHAKE kicks nearby players' views and pushes nearby physics objects, FX_MODEL/FX_PARTICLE/FX_ATTACHENTITY create or track a render entity, FX_LAUNCH spawns and launches a projectile entityDef on the server. Lights and models get ApplyFade().
     @param time [EN] current game time in milliseconds (usually gameLocal.time).
                 [RU] текущее игровое время в миллисекундах (обычно gameLocal.time).
[RU] idEntityFx::Run: продвигает все рабочие действия на игровое время time. Для каждого действия с start != -1: пропускает, пока time < start + delay*1000; вычисляет actualStart = start + delay*1000 и pct = (time - actualStart) / (1000 * fxaction.duration). Если pct >= 1, действие завершено: start = -1 и, если задан fxaction.restart, выбирается новая задержка (случайная или фиксированная) и start = time. Иначе действиям, чьё имя перечислено в fxaction.fire, ставится delay = 0 (запустятся на следующем кадре), выбирается целевое действие (своё laction при sibling == -1, иначе действие-sibling), и выполняется его тип: FX_LIGHT создаёт свет рендерера (FX_ATTACHLIGHT использует свет соседа), FX_SOUND один раз запускает звуковой шейдер и привязывает его к светам, FX_DECAL проецирует одну декаль, FX_SHAKE толкает вид игроков рядом и толкает физические объекты, FX_MODEL/FX_PARTICLE/FX_ATTACHENTITY создают или сопровождают сущность рендерера, FX_LAUNCH на сервере создаёт и запускает снаряд из entityDef. К светам и моделям применяется ApplyFade().
================
*/
void idEntityFx::Run( int time ) {
	// [EN] ieff: outer loop index over fxEffect->events; j: inner loop index (fire lookup, nostands sweep, light sound reference update, client loop);
	//      ent: spawned projectile entity; projectileDef: projectile entityDef dictionary; projectile: typed projectile pointer (all NULL until FX_LAUNCH).
	// [RU] ieff: индекс внешнего цикла по fxEffect->events; j: индекс внутреннего цикла (поиск fire, проход noshadows, обновление звука у светов, цикл клиентов);
	//      ent: созданная сущность снаряда; projectileDef: словарь entityDef снаряда; projectile: типизированный указатель на снаряд (все NULL до FX_LAUNCH).
	int ieff, j;
	idEntity *ent = NULL;
	const idDict *projectileDef = NULL;
	idProjectile *projectile = NULL;

	// [EN] No declaration loaded: nothing to process.
	// [RU] Объявление не загружено: обрабатывать нечего.
	if ( !fxEffect ) {
		return;
	}

	// [EN] Each declaration event is paired with the runtime action at the same index; laction.start == -1 means that action is already finished/disabled.
	// [RU] Каждое событие объявления сопоставлено с рабочим действием по тому же индексу; laction.start == -1 означает, что действие уже завершено/отключено.
	for( ieff = 0; ieff < fxEffect->events.Num(); ieff++ ) {
		const idFXSingleAction& fxaction = fxEffect->events[ieff];
		idFXLocalAction& laction = actions[ieff];

		// [EN] Translation of the original note above: if we're currently done with this one (start == -1) — skip it.
		// [RU] Перевод исходного комментария выше: если с этим действием сейчас покончено (start == -1) — пропускаем.
		//
		// if we're currently done with this one
		//
		if ( laction.start == -1 ) {
			continue;
		}

		//
		// [EN] Translation of the original note above: see if it's delayed. laction.delay is in seconds; the condition is an odd original way of writing time < laction.start + delay*1000 (both sides contain laction.start + (time - laction.start)).
		// [RU] Перевод исходного комментария выше: проверить, есть ли задержка. laction.delay задана в секундах; условие — странная исходная запись time < laction.start + delay*1000 (слева и справа стоит laction.start + (time - laction.start)).
		//
		// see if it's delayed
		//
		if ( laction.delay ) {
			if ( laction.start + (time - laction.start) < laction.start + (laction.delay * 1000) ) {
				continue;
			}
		}

		//
		// [EN] Translation of the original note above: each event can have its own delay and restart. actualStart shifts the start by delay seconds in ms; pct is the elapsed fraction of fxaction.duration (seconds) and values >= 1 finish the action.
		// [RU] Перевод исходного комментария выше: у каждого события могут быть свои задержка и перезапуск. actualStart сдвигает старт на delay секунд в мс; pct — доля истёкшей длительности fxaction.duration (в секундах), значения >= 1 завершают действие.
		//
		// each event can have it's own delay and restart
		//
		int actualStart = laction.delay ? laction.start + (int)( laction.delay * 1000 ) : laction.start;
		float pct = (float)( time - actualStart ) / (1000 * fxaction.duration );
		if ( pct >= 1.0f ) {
			laction.start = -1;
			float totalDelay = 0.0f;
			// [EN] Restart: pick a new totalDelay (random between random1/random2 or fixed delay, in seconds), store it in laction.delay and set start = time so the whole action (delay + duration) repeats. Restarted actions skip the normal type execution on this frame via continue.
			// [RU] Перезапуск: выбираем новую totalDelay (случайно между random1/random2 или фиксированный delay, в секундах), сохраняем в laction.delay и ставим start = time, чтобы действие (задержка + длительность) повторилось. Перезапущенные действия пропускают обычное выполнение типа в этом кадре через continue.
			if ( fxaction.restart ) {
				if ( fxaction.random1 || fxaction.random2 ) {
					totalDelay = fxaction.random1 + gameLocal.random.RandomFloat() * (fxaction.random2 - fxaction.random1);
				} else {
					totalDelay = fxaction.delay;
				}
				laction.delay = totalDelay;
				laction.start = time;
			} 
			continue;
		}

		// [EN] "fire" link: if this action names another event in the same FX system, all actions whose name matches case-insensitively (Icmp) get delay = 0 so they start right away. Note: this is evaluated every frame while the action runs, resetting those delays each time they are set.
		// [RU] Связь "fire": если действие называет другое событие в той же FX-системе, всем действиям с совпадающим без учёта регистра именем (Icmp) ставится delay = 0, чтобы они запустились сразу. Замечание: это выполняется каждый кадр, пока действие активно, каждый раз сбрасывая задержки этих действий.
		if ( fxaction.fire.Length() ) {
			for( j = 0; j < fxEffect->events.Num(); j++ ) {
				if ( fxEffect->events[j].name.Icmp( fxaction.fire ) == 0 ) {
					actions[j].delay = 0;
				}
			}
		}

		// [EN] useAction: target runtime action that owns the renderer objects. sibling == -1 means "use my own state"; otherwise the declaration links this action (e.g. FX_ATTACHLIGHT / FX_ATTACHENTITY / FX_PARTICLE) to the action at index fxaction.sibling, sharing its light/model.
		// [RU] useAction: целевое рабочее действие, владеющее объектами рендерера. sibling == -1 — «использовать своё состояние»; иначе объявление связывает действие (например, FX_ATTACHLIGHT / FX_ATTACHENTITY / FX_PARTICLE) с действием по индексу fxaction.sibling, разделяя его свет/модель.
		idFXLocalAction *useAction;
		if ( fxaction.sibling == -1 ) {
			useAction = &laction;
		} else {
			useAction = &actions[fxaction.sibling];
		}
		assert( useAction );

		switch( fxaction.type ) {
			// [EN] Light actions: FX_LIGHT builds a new renderLight_t (origin = entity origin + fxaction.offset, axis = entity axis, equal lightRadius in all three axes, material/shader from fxaction.data looked up non-fatally, RGB from lightColor, TIMESCALE 1, TIMEOFFSET -MS2SEC(time) so time-based light shaders start at zero, referenceSound = entity's sound, pointLight = true, optional noShadows) and registers it with AddLightDef. FX_ATTACHLIGHT itself creates nothing: it relies on the light already created through the shared useAction (typically a sibling action). Original quirk: the "noshadows" branch sets noShadow = true in every existing renderEntity but does not call UpdateEntityDef, so the change may only reach the renderer on a later update.
			// [RU] Действия света: FX_LIGHT собирает новый renderLight_t (origin = origin сущности + fxaction.offset, axis = ось сущности, одинаковый lightRadius по всем трём осям, материал/шейдер из fxaction.data ищется без фатальной ошибки, RGB из lightColor, TIMESCALE 1, TIMEOFFSET -MS2SEC(time), чтобы шейдеры света с анимацией по времени начинались с нуля, referenceSound = звук сущности, pointLight = true, при необходимости noShadows) и регистрирует его через AddLightDef. FX_ATTACHLIGHT сам ничего не создаёт: он пользуется светом, уже созданным через общий useAction (обычно sibling-действием). Особенность оригинала: ветка "noshadows" ставит noShadow = true во всех существующих renderEntity, но не вызывает UpdateEntityDef, поэтому изменение может дойти до рендерера только при следующем обновлении.
			case FX_ATTACHLIGHT:
			case FX_LIGHT: {
				if ( useAction->lightDefHandle == -1 ) {
					if ( fxaction.type == FX_LIGHT ) {
						memset( &useAction->renderLight, 0, sizeof( renderLight_t ) );
						useAction->renderLight.origin = GetPhysics()->GetOrigin() + fxaction.offset;
						useAction->renderLight.axis = GetPhysics()->GetAxis();
						useAction->renderLight.lightRadius[0] = fxaction.lightRadius;
						useAction->renderLight.lightRadius[1] = fxaction.lightRadius;
						useAction->renderLight.lightRadius[2] = fxaction.lightRadius;
						useAction->renderLight.shader = declManager->FindMaterial( fxaction.data, false );
						useAction->renderLight.shaderParms[ SHADERPARM_RED ]	= fxaction.lightColor.x;
						useAction->renderLight.shaderParms[ SHADERPARM_GREEN ]	= fxaction.lightColor.y;
						useAction->renderLight.shaderParms[ SHADERPARM_BLUE ]	= fxaction.lightColor.z;
						useAction->renderLight.shaderParms[ SHADERPARM_TIMESCALE ]	= 1.0f;
						useAction->renderLight.shaderParms[ SHADERPARM_TIMEOFFSET ] = -MS2SEC( time );
						useAction->renderLight.referenceSound = refSound.referenceSound;
						useAction->renderLight.pointLight = true;
						if ( fxaction.noshadows ) {
							useAction->renderLight.noShadows = true;
						}
						useAction->lightDefHandle = gameRenderWorld->AddLightDef( &useAction->renderLight );
					}
					// [EN] Disable shadow casting on all model actions currently present in the renderer. Original behavior: modifies the stored descriptions only (see note above).
					// [RU] Отключаем отбрасывание теней у всех действий-моделей, уже присутствующих в рендерере. Так в оригинале: меняются только сохранённые описания (см. примечание выше).
					if ( fxaction.noshadows ) {
						for( j = 0; j < fxEffect->events.Num(); j++ ) {
							idFXLocalAction& laction2 = actions[j];
							if ( laction2.modelDefHandle != -1 ) {
								laction2.renderEntity.noShadow = true;
							}
						}
					}
				}
				ApplyFade( fxaction, *useAction, time, actualStart );
				break;
			}
			// [EN] Sound action: once (soundStarted flag) looks up the sound shader fxaction.data and starts it on this entity via StartSoundShader with SND_CHANNEL_ANY (any free channel), zero volume offset, not looping. Then updates every active render light so its referenceSound points at this entity's sound (needed for light shaders that react to sound).
			// [RU] Действие звука: один раз (флаг soundStarted) находит звуковой шейдер fxaction.data и запускает его на этой сущности через StartSoundShader с SND_CHANNEL_ANY (любой свободный канал), нулевым смещением громкости, без зацикливания. Затем обновляет каждый активный свет рендерера, чтобы его referenceSound указывал на звук этой сущности (нужно шейдерам света, реагирующим на звук).
			case FX_SOUND: {
				if ( !useAction->soundStarted ) {
					useAction->soundStarted = true;
					const idSoundShader *shader = declManager->FindSound(fxaction.data);
					StartSoundShader( shader, SND_CHANNEL_ANY, 0, false, NULL );
					for( j = 0; j < fxEffect->events.Num(); j++ ) {
						idFXLocalAction& laction2 = actions[j];
						if ( laction2.lightDefHandle != -1 ) {
							laction2.renderLight.referenceSound = refSound.referenceSound;
							gameRenderWorld->UpdateLightDef( laction2.lightDefHandle, &laction2.renderLight );
						}
					}
				}
				break;
			}
			// [EN] Decal action: once (decalDropped flag) projects a decal of material fxaction.data: gameLocal.ProjectDecal(origin, gravity direction, depth 8.0, parallel = true, size = fxaction.size, material). Gravity is used as the projection direction (usually straight down), so the decal lands on the surface below the entity origin.
			// [RU] Действие декали: один раз (флаг decalDropped) проецирует декаль материала fxaction.data: gameLocal.ProjectDecal(origin, направление гравитации, глубина 8.0, parallel = true, размер fxaction.size, материал). Гравитация используется как направление проекции (обычно вниз), поэтому декаль ложится на поверхность под origin сущности.
			case FX_DECAL: {
				if ( !useAction->decalDropped ) {
					useAction->decalDropped = true;
					gameLocal.ProjectDecal( GetPhysics()->GetOrigin(), GetPhysics()->GetGravity(), 8.0f, true, fxaction.size, fxaction.data ); 
				}
				break;
			}
			// [EN] Shake action: once (shakeStarted flag) applies view kick to every player within fxaction.shakeDistance world units (squared distance check) using the player's playerView.DamageImpulse(fxaction.offset, &args) where args holds "kick_time" = shakeTime and "kick_amplitude" = shakeAmplitude. In multiplayer a player bound to this entity can be skipped when shakeIgnoreMaster is set. If shakeImpulse and shakeDistance are non-zero, also pushes physics objects via gameLocal.RadiusPush(origin, shakeDistance, shakeImpulse, this, ignore_ent, 1.0f, true); in multiplayer ignore_ent is this entity (or its bind master if shakeIgnoreMaster). Original comment "lookup the ent we are bound to?" is a question left in the code.
			// [RU] Действие тряски: один раз (флаг shakeStarted) применяет толчок вида каждому игроку в пределах fxaction.shakeDistance мировых юнитов (проверка квадрата расстояния) через playerView.DamageImpulse(fxaction.offset, &args), где в args лежат "kick_time" = shakeTime и "kick_amplitude" = shakeAmplitude. В мультиплеере игрок, привязанный к этой сущности, может быть пропущен при shakeIgnoreMaster. Если shakeImpulse и shakeDistance не нулевые, дополнительно толкает физические объекты через gameLocal.RadiusPush(origin, shakeDistance, shakeImpulse, this, ignore_ent, 1.0f, true); в мультиплеере ignore_ent — эта сущность (или её bind-мастер при shakeIgnoreMaster). Исходный комментарий «lookup the ent we are bound to?» — оставленный в коде вопрос.
			case FX_SHAKE: {
				if ( !useAction->shakeStarted ) {
					idDict args;
					args.Clear();
					args.SetFloat( "kick_time", fxaction.shakeTime );
					args.SetFloat( "kick_amplitude", fxaction.shakeAmplitude );
					for ( j = 0; j < gameLocal.numClients; j++ ) {
						idPlayer *player = gameLocal.GetClientByNum( j );
						if ( player && ( player->GetPhysics()->GetOrigin() - GetPhysics()->GetOrigin() ).LengthSqr() < Square( fxaction.shakeDistance ) ) {
							if ( !gameLocal.isMultiplayer || !fxaction.shakeIgnoreMaster || GetBindMaster() != player ) {
								player->playerView.DamageImpulse( fxaction.offset, &args );
							}
						}
					}
					// [EN] Physics push: RadiusPush finds physics objects within shakeDistance units of this entity's origin and applies an impulse scaled by shakeImpulse; inflictor = this, ignore = ignore_ent (NULL on single-player so nothing is ignored), inflictorScale = 1.0, quake = true (original quake-style falloff/push flag).
					// [RU] Физический толчок: RadiusPush находит физические объекты в пределах shakeDistance юнитов от origin сущности и применяет импульс, масштабированный shakeImpulse; inflictor = this, ignore = ignore_ent (в одиночной игре NULL, никто не игнорируется), inflictorScale = 1.0, quake = true (исходный флаг толчка в стиле Quake).
					if ( fxaction.shakeImpulse != 0.0f && fxaction.shakeDistance != 0.0f ) {
						idEntity *ignore_ent = NULL;
						if ( gameLocal.isMultiplayer ) {
							ignore_ent = this;
							if ( fxaction.shakeIgnoreMaster ) {
								ignore_ent = GetBindMaster();
							}
						}
						// lookup the ent we are bound to?
						gameLocal.RadiusPush( GetPhysics()->GetOrigin(), fxaction.shakeDistance, fxaction.shakeImpulse, this, ignore_ent, 1.0f, true );
					}
					useAction->shakeStarted = true;
				}
				break;
			}
			// [EN] Model/particle/attach action: on first run (modelDefHandle == -1) builds renderEntity_t: origin = entity origin + fxaction.offset; axis = fxaction.axis when explicitAxis is set, otherwise the owning entity's physics axis; hModel from fxaction.data; shaderParms RGB = 1, TIMEOFFSET = -MS2SEC(time), shaderParms[3] = 1, shaderParms[5] = 0; bounds taken from the model if found (Bounds(&renderEntity)); then registers it with AddEntityDef. On later frames, when fxaction.trackOrigin is true, the stored origin/axis are updated to follow the entity (original behavior: no UpdateEntityDef call here; the renderer picks changes up through the entity's normal presentation/callback path).
			// [RU] Действие модели/частиц/прикрепления: при первом выполнении (modelDefHandle == -1) собирает renderEntity_t: origin = origin сущности + fxaction.offset; axis = fxaction.axis при explicitAxis, иначе физическая ось сущности-владельца; hModel из fxaction.data; shaderParms RGB = 1, TIMEOFFSET = -MS2SEC(time), shaderParms[3] = 1, shaderParms[5] = 0; габариты берутся у модели, если она найдена (Bounds(&renderEntity)); затем регистрирует через AddEntityDef. На следующих кадрах при fxaction.trackOrigin сохранённые origin/axis обновляются вслед за сущностью (так в оригинале: вызова UpdateEntityDef здесь нет; рендерер забирает изменения через обычный путь презентации/колбэка сущности).
			case FX_ATTACHENTITY:
			case FX_PARTICLE:
			case FX_MODEL: {
				if ( useAction->modelDefHandle == -1 ) {
					memset( &useAction->renderEntity, 0, sizeof( renderEntity_t ) );
					useAction->renderEntity.origin = GetPhysics()->GetOrigin() + fxaction.offset;
					useAction->renderEntity.axis = (fxaction.explicitAxis) ? fxaction.axis : GetPhysics()->GetAxis();
					useAction->renderEntity.hModel = renderModelManager->FindModel( fxaction.data );
					useAction->renderEntity.shaderParms[ SHADERPARM_RED ]		= 1.0f;
					useAction->renderEntity.shaderParms[ SHADERPARM_GREEN ]		= 1.0f;
					useAction->renderEntity.shaderParms[ SHADERPARM_BLUE ]		= 1.0f;
					useAction->renderEntity.shaderParms[ SHADERPARM_TIMEOFFSET ] = -MS2SEC( time );
					useAction->renderEntity.shaderParms[3] = 1.0f;
					useAction->renderEntity.shaderParms[5] = 0.0f;
					if ( useAction->renderEntity.hModel ) {
						useAction->renderEntity.bounds = useAction->renderEntity.hModel->Bounds( &useAction->renderEntity );
					}
					useAction->modelDefHandle = gameRenderWorld->AddEntityDef( &useAction->renderEntity );
				} else if ( fxaction.trackOrigin ) {
					useAction->renderEntity.origin = GetPhysics()->GetOrigin() + fxaction.offset;
					useAction->renderEntity.axis = fxaction.explicitAxis ? fxaction.axis : GetPhysics()->GetAxis();
				}
				ApplyFade( fxaction, *useAction, time, actualStart );
				break;
			}
			// [EN] Launch action: spawns and fires a projectile. On a multiplayer client it just sets launched = true without spawning, because clients never spawn entities outside ClientReadSnapshot (translation of the original note). On the server (or single-player), once (launched flag): clear projectile, look up entityDef dictionary fxaction.data without fallback (false; original FIXME says caching may be needed if slow), warn "projectile '...' not found" if missing, otherwise SpawnEntityDef(*projectileDef, &ent, false) (false = do not apply default args), and if the spawned entity is an idProjectile: Create(this, entity origin, entity forward axis x) sets owner/start/direction, then Launch(origin, forward direction, vec3_origin) fires it with zero extra velocity offset.
			// [RU] Действие запуска: создаёт и запускает снаряд. На клиенте мультиплеера просто ставит launched = true без спавна, потому что клиенты не создают сущностей вне ClientReadSnapshot (перевод исходного комментария). На сервере (или в одиночной игре), один раз (флаг launched): очищаем projectile, ищем словарь entityDef fxaction.data без подстановки по умолчанию (false; исходный FIXME: возможно, стоит кэшировать, если медленно), предупреждаем "projectile '...' not found" при отсутствии, иначе SpawnEntityDef(*projectileDef, &ent, false) (false = не применять аргументы по умолчанию), и если созданная сущность — idProjectile: Create(this, origin сущности, передняя ось x) задаёт владельца/старт/направление, затем Launch(origin, направление вперёд, vec3_origin) запускает снаряд с нулевой дополнительной скоростью.
			case FX_LAUNCH: {
				if ( gameLocal.isClient ) {
					// client never spawns entities outside of ClientReadSnapshot
					useAction->launched = true;
					break;
				}
				if ( !useAction->launched ) {
					useAction->launched = true;
					projectile = NULL;
					// FIXME: may need to cache this if it is slow
					projectileDef = gameLocal.FindEntityDefDict( fxaction.data, false );
					if ( !projectileDef ) {
						gameLocal.Warning( "projectile \'%s\' not found", fxaction.data.c_str() );
					} else {
						gameLocal.SpawnEntityDef( *projectileDef, &ent, false );
						if ( ent && ent->IsType( idProjectile::Type ) ) {
							projectile = ( idProjectile * )ent;
							projectile->Create( this, GetPhysics()->GetOrigin(), GetPhysics()->GetAxis()[0] );
							projectile->Launch( GetPhysics()->GetOrigin(), GetPhysics()->GetAxis()[0], vec3_origin );
						}
					}
				}
				break;
			}
		}
	}
}

/*
================
idEntityFx::idEntityFx
================
*/
/*
================
[EN] idEntityFx: constructor. No declaration loaded (fxEffect = NULL), not started (started = -1), rate limiter off (nextTriggerTime = -1), and fl.networkSync = true so the game replicates this entity's snapshots to clients.
[RU] idEntityFx: конструктор. Объявление не загружено (fxEffect = NULL), не запущено (started = -1), ограничитель частоты выключен (nextTriggerTime = -1), fl.networkSync = true включает сетевую репликацию снапшотов этой сущности клиентам.
================
*/
idEntityFx::idEntityFx() {
	fxEffect = NULL;
	started = -1;
	nextTriggerTime = -1;
	fl.networkSync = true;
}

/*
================
idEntityFx::~idEntityFx
================
*/
/*
================
[EN] idEntityFx::~idEntityFx: destructor. CleanUp() frees all renderer lights/models created by actions; fxEffect is only cleared (the declaration belongs to declManager and is never deleted here).
[RU] idEntityFx::~idEntityFx: деструктор. CleanUp() освобождает все света/модели рендерера, созданные действиями; fxEffect только обнуляется (объявление принадлежит declManager и здесь не удаляется).
================
*/
idEntityFx::~idEntityFx() {
	CleanUp();
	fxEffect = NULL;
}

/*
================
idEntityFx::Spawn
================
*/
/*
================
[EN] idEntityFx::Spawn: map entity initialization. Returns immediately when the g_skipFX cvar is enabled. Resets nextTriggerTime = 0 and fxEffect = NULL; reads the optional "fx" spawnarg into fx and copies it to systemName. If the entity is not marked "triggered", sets the effect up now and, when any of spawnargs "test", "start" or non-zero "restart" is present, posts EV_Activate to itself at time 0 so playback starts on the next event pass. A "triggered" entity does nothing until activated externally.
[RU] idEntityFx::Spawn: инициализация сущности на карте. Сразу выходит при включённом cvar g_skipFX. Сбрасывает nextTriggerTime = 0 и fxEffect = NULL; читает необязательный spawnarg "fx" в fx и копирует его в systemName. Если сущность не помечена "triggered", сразу готовит эффект и при наличии любого из spawnargs "test", "start" или ненулевого "restart" отправляет EV_Activate самому себе на время 0, чтобы воспроизведение началось на следующем проходе событий. Сущность с "triggered" ничего не делает до внешней активации.
================
*/
void idEntityFx::Spawn( void ) {

	// [EN] g_skipFX: cvar that disables all FX entities (used when effects are turned off by the user/performance settings).
	// [RU] g_skipFX: cvar, отключающий все FX-сущности (используется, когда эффекты выключены настройками пользователя/производительности).
	if ( g_skipFX.GetBool() ) {
		return;
	}

	// [EN] fx: borrowed pointer to the "fx" spawnarg string (empty string if the key is missing); nextTriggerTime = 0 allows the first trigger immediately; fxEffect is cleared until Setup() loads the declaration.
	// [RU] fx: заимствованный указатель на строку spawnarg "fx" (пустая строка, если ключа нет); nextTriggerTime = 0 разрешает первый триггер сразу; fxEffect очищается до загрузки объявления в Setup().
	const char *fx;
	nextTriggerTime = 0;
	fxEffect = NULL;
		// [EN] GetString fills fx with the spawnarg value (default "" when missing) and returns true when the key exists; systemName keeps a copy for save/load and network.
		// [RU] GetString заполняет fx значением spawnarg (по умолчанию "", если ключа нет) и возвращает true при наличии ключа; systemName хранит копию для сохранений и сети.
	if ( spawnArgs.GetString( "fx", "", &fx ) ) {
		systemName = fx;
	}
	// [EN] Non-triggered effects start automatically. "test" / "start" / non-zero "restart" (GetFloat used as boolean) cause an EV_Activate message to self at delay 0; note that "test" also makes Event_ClearFx replay the effect forever.
	// [RU] Нетриггерные эффекты запускаются сами. "test" / "start" / ненулевой "restart" (GetFloat используется как логическое значение) вызывают EV_Activate самому себе с задержкой 0; заметим, что "test" также заставляет Event_ClearFx повторять эффект бесконечно.
	if ( !spawnArgs.GetBool( "triggered" ) ) {
		Setup( fx );
		if ( spawnArgs.GetBool( "test" ) || spawnArgs.GetBool( "start" ) || spawnArgs.GetFloat ( "restart" ) ) {
			PostEventMS( &EV_Activate, 0, this );
		}
	}
}

/*
================
idEntityFx::Think

  Clears any visual fx started when {item,mob,player} was spawned
================
*/
/*
================
[EN] idEntityFx::Think: per-frame update. Translation of the original note above: clears any visual fx started when {item,mob,player} was spawned (describes why the entity cleans up). Implementation: returns if g_skipFX is on; while TH_THINK is set calls Run(gameLocal.time) to advance actions (creating/updating lights and models, sounds, shakes, decals, projectiles); always calls RunPhysics() and Present().
[RU] idEntityFx::Think: обновление каждый кадр. Перевод исходного комментария выше: очищает визуальные эффекты, запущенные при спавне {item,mob,player}. Реализация: выходит при включённом g_skipFX; пока установлен TH_THINK, вызывает Run(gameLocal.time) для продвижения действий (создание/обновление светов и моделей, звуки, тряска, декали, снаряды); всегда вызывает RunPhysics() и Present().
================
*/
void idEntityFx::Think( void ) {
	if ( g_skipFX.GetBool() ) {
		return;
	}

	if ( thinkFlags & TH_THINK ) {
		Run( gameLocal.time );
	}

	RunPhysics();
	Present();
}

/*
================
idEntityFx::Event_ClearFx

  Clears any visual fx started when item(mob) was spawned
================
*/
/*
================
[EN] idEntityFx::Event_ClearFx: handler for EV_Fx_KillFx (scheduled after the effect duration). Returns if g_skipFX is on. Stops playback, cleans renderer resources and deactivates TH_THINK. Then: if spawnarg "test" is true, re-posts EV_Activate to itself at 0 (looping test effect); otherwise, when spawnarg "restart" (float) is non-zero or "triggered" is false, reads "restart" seconds (default 0): 0 posts EV_Remove after 0.1 s (one-shot entity deletes itself), non-zero multiplies it by a random float in [0,1) and posts EV_Activate after that random delay (respawn/retrigger effect).
[RU] idEntityFx::Event_ClearFx: обработчик EV_Fx_KillFx (планируется по истечении длительности эффекта). Выходит при включённом g_skipFX. Останавливает воспроизведение, очищает ресурсы рендерера и снимает TH_THINK. Затем: при spawnarg "test" снова отправляет EV_Activate самому себе на 0 (зацикленный тестовый эффект); иначе, если spawnarg "restart" (float) не ноль или "triggered" ложен, читает "restart" секунд (по умолчанию 0): 0 — отправляет EV_Remove через 0.1 с (одноразовая сущность удаляет себя), не ноль — умножает на случайный float из [0,1) и отправляет EV_Activate через эту случайную задержку (эффект повторного появления).
================
*/
void idEntityFx::Event_ClearFx( void ) {

	if ( g_skipFX.GetBool() ) {
		return;
	}

	// [EN] Stop() frees renderer objects and sets started = -1; CleanUp() here repeats the free pass (harmless since handles are already -1) and BecomeInactive(TH_THINK) stops per-frame Run().
	// [RU] Stop() освобождает объекты рендерера и ставит started = -1; CleanUp() здесь повторяет очистку (безвредно, дескрипторы уже -1), а BecomeInactive(TH_THINK) останавливает ежкадровый Run().
	Stop();
	CleanUp();
	BecomeInactive( TH_THINK );

	// [EN] "test": continuously restart. Else if "restart" is set or entity is not "triggered": rest = spawnarg "restart" in seconds (default "0"); rest == 0 removes the entity shortly, otherwise waits a random fraction of rest seconds and activates itself again.
	// [RU] "test": бесконечно перезапускать. Иначе если задан "restart" или сущность не "triggered": rest = spawnarg "restart" в секундах (по умолчанию "0"); rest == 0 вскоре удаляет сущность, иначе ждёт случайную долю rest секунд и снова активирует себя.
	if ( spawnArgs.GetBool("test") ) {
		PostEventMS( &EV_Activate, 0, this );
	} else {
		if ( spawnArgs.GetFloat( "restart" ) || !spawnArgs.GetBool( "triggered")) {
			float rest = spawnArgs.GetFloat( "restart", "0" );
			if ( rest == 0.0f ) {
				PostEventSec( &EV_Remove, 0.1f );
			} else {
				rest *= gameLocal.random.RandomFloat();
				PostEventSec( &EV_Activate, rest, this );
			}
		}
	}
}

/*
================
idEntityFx::Event_Trigger
================
*/
/*
================
[EN] idEntityFx::Event_Trigger: handler for EV_Activate (map triggers/scripts). Returns if g_skipFX is on or gameLocal.time < nextTriggerTime (rate limit). If spawnarg "fx" is present (non-empty name): Setup(fx) loads the declaration (if not yet loaded), Start(gameLocal.time) starts playback, EV_Fx_KillFx is posted after Duration() ms to clean up, and BecomeActive(TH_THINK) enables Think()->Run(). Reads "fxActionDelay" (seconds): nextTriggerTime = now + SEC2MS(fxActionDelay) when non-zero, otherwise now + 1 ms so the same effect cannot be triggered twice in one frame. Always posts EV_Fx_Action after fxActionDelay seconds with activator as its entity argument; idEntityFx itself does not map EV_Fx_Action (only subclasses like idTeleporter handle it).
     @param activator [EN] entity that activated this effect; forwarded to EV_Fx_Action handlers.
                      [RU] сущность, активировавшая эффект; передаётся в обработчики EV_Fx_Action.
[RU] idEntityFx::Event_Trigger: обработчик EV_Activate (триггеры карты/скрипты). Выходит при включённом g_skipFX или gameLocal.time < nextTriggerTime (ограничитель частоты). Если spawnarg "fx" задан (непустое имя): Setup(fx) загружает объявление (если ещё не загружено), Start(gameLocal.time) запускает воспроизведение, через Duration() мс отправляется EV_Fx_KillFx для очистки, а BecomeActive(TH_THINK) включает Think()->Run(). Читает "fxActionDelay" (секунды): nextTriggerTime = now + SEC2MS(fxActionDelay) при ненулевом значении, иначе now + 1 мс, чтобы эффект нельзя было запустить дважды в одном кадре. Всегда отправляет EV_Fx_Action через fxActionDelay секунд с активатором в качестве аргумента-сущности; сам idEntityFx не привязывает EV_Fx_Action (его обрабатывают только наследники вроде idTeleporter).
================
*/
void idEntityFx::Event_Trigger( idEntity *activator ) {

	if ( g_skipFX.GetBool() ) {
		return;
	}

	// [EN] fxActionDelay: delay in seconds from spawnarg "fxActionDelay" (default 0) used both as rate-limit interval and as the delay of EV_Fx_Action; fx: pointer to the "fx" spawnarg string.
	// [RU] fxActionDelay: задержка в секундах из spawnarg "fxActionDelay" (по умолчанию 0), используется и как интервал ограничителя частоты, и как задержка EV_Fx_Action; fx: указатель на строку spawnarg "fx".
	float		fxActionDelay;
	const char *fx;

	// [EN] Rate limiter: ignore triggers arriving before nextTriggerTime (set below after each accepted trigger).
	// [RU] Ограничитель частоты: игнорируем активации раньше nextTriggerTime (выставляется ниже после каждого принятого триггера).
	if ( gameLocal.time < nextTriggerTime ) {
		return;
	}

	// [EN] Effect setup and start: Setup() loads the declaration only if started < 0; Start() re-arms every action at the current time; EV_Fx_KillFx is scheduled after the computed effect duration; TH_THINK makes Think() call Run() each frame.
	// [RU] Подготовка и запуск: Setup() загружает объявление только если started < 0; Start() заново взводит все действия на текущее время; EV_Fx_KillFx планируется через вычисленную длительность эффекта; TH_THINK заставляет Think() вызывать Run() каждый кадр.
	if ( spawnArgs.GetString( "fx", "", &fx) ) {
		Setup( fx );
		Start( gameLocal.time );
		PostEventMS( &EV_Fx_KillFx, Duration() );
		BecomeActive( TH_THINK );
	}

	fxActionDelay = spawnArgs.GetFloat( "fxActionDelay" );
	if ( fxActionDelay != 0.0f ) {
		nextTriggerTime = gameLocal.time + SEC2MS( fxActionDelay );
	} else {
		// [EN] Translation of the original note above: prevent multiple triggers on the same frame. Without fxActionDelay the cooldown is just 1 ms, i.e. one game tick.
		// [RU] Перевод исходного комментария выше: не допустить нескольких срабатываний в одном кадре. Без fxActionDelay пауза всего 1 мс, т.е. один игровой тик.
		// prevent multiple triggers on same frame
		nextTriggerTime = gameLocal.time + 1;
	}
	PostEventSec( &EV_Fx_Action, fxActionDelay, activator );
}


/*
================
idEntityFx::StartFx
================
*/
/*
================
[EN] idEntityFx::StartFx: static helper that creates and starts an idEntityFx playing effect fx. Returns NULL when g_skipFX is on or fx is NULL/empty. Builds a temporary idDict with "start" = true and "fx" = fx and spawns an idEntityFx through gameLocal.SpawnEntityType(). If the declaration names a joint, the new entity is bound to that joint of ent (BindToJoint(ent, joint, true)) and its local origin is reset to zero; otherwise its world pose is set from useOrigin/useAxis when non-NULL, falling back to ent's physics origin/axis. When bind is true and ent is not the world entity, the effect entity is bound to ent so it moves with it (original note: never bind to world spawn). Finally Show() makes it visible and the new entity is returned.
     @param fx [EN] name of the FX declaration to play; NULL or empty returns NULL.
               [RU] имя объявления FX для воспроизведения; NULL или пустая строка возвращают NULL.
     @param useOrigin [EN] optional world origin for the effect; NULL uses ent's physics origin (ignored for joint-bound effects).
                      [RU] необязательный мировой origin эффекта; NULL — берётся физический origin ent (игнорируется при привязке к суставу).
     @param useAxis [EN] optional world orientation for the effect; NULL uses ent's physics axis (ignored for joint-bound effects).
                    [RU] необязательная мировая ориентация эффекта; NULL — берётся физическая ось ent (игнорируется при привязке к суставу).
     @param ent [EN] entity the effect belongs to (supplies joints or default origin/axis); must not be NULL.
               [RU] сущность, к которой относится эффект (даёт суставы или origin/axis по умолчанию); не должна быть NULL.
     @param bind [EN] when true, bind the spawned effect entity to ent so it follows it.
                [RU] если true — привязать созданную сущность эффекта к ent, чтобы она следовала за ней.
     @return [EN] pointer to the spawned idEntityFx, or NULL if effects are disabled or fx is empty.
             [RU] указатель на созданную idEntityFx или NULL, если эффекты отключены или fx пуст.
[RU] idEntityFx::StartFx: статический помощник, создающий и запускающий idEntityFx с эффектом fx. Возвращает NULL при включённом g_skipFX или пустом/нулевом fx. Собирает временный idDict с "start" = true и "fx" = fx и создаёт idEntityFx через gameLocal.SpawnEntityType(). Если в объявлении указан сустав, новая сущность привязывается к этому суставу ent (BindToJoint(ent, joint, true)) и её локальный origin обнуляется; иначе её мировое положение берётся из useOrigin/useAxis (если не NULL), иначе из физических origin/axis сущности ent. При bind == true и ent не равной мировой сущности эффект привязывается к ent и следует за ней (исходный комментарий: никогда не привязывать к спавну мира). В конце Show() делает сущность видимой, и она возвращается.
================
*/
idEntityFx *idEntityFx::StartFx( const char *fx, const idVec3 *useOrigin, const idMat3 *useAxis, idEntity *ent, bool bind ) {

	if ( g_skipFX.GetBool() || !fx || !*fx ) {
		return NULL;
	}

	// [EN] args: temporary spawnargs dictionary for the new effect entity ("start" makes Spawn() post EV_Activate at once; "fx" selects the declaration);
	//      nfx: created effect entity (cast from SpawnEntityType result; original code dereferences it without a NULL check).
	// [RU] args: временный словарь spawnargs для новой сущности эффекта ("start" заставляет Spawn() сразу отправить EV_Activate; "fx" выбирает объявление);
	//      nfx: созданная сущность эффекта (приведение результата SpawnEntityType; оригинал разыменовывает её без проверки на NULL).
	idDict args;
	args.SetBool( "start", true );
	args.Set( "fx", fx );
	idEntityFx *nfx = static_cast<idEntityFx *>( gameLocal.SpawnEntityType( idEntityFx::Type, &args ) );
	// [EN] Joint binding path: if the declaration names a model joint, bind the effect entity to that joint of ent (true = keep current world transform until updated) and clear its local origin so it sits exactly at the joint. Otherwise place it at the given world origin/axis or inherit ent's physics pose.
	// [RU] Ветка привязки к суставу: если в объявлении указан сустав модели, привязываем сущность эффекта к этому суставу ent (true = сохранить текущее мировое преобразование до обновления) и обнуляем локальный origin, чтобы эффект находился точно в суставе. Иначе ставим заданные мировые origin/axis или наследуем физическое положение ent.
	if ( nfx->Joint() && *nfx->Joint() ) {
		nfx->BindToJoint( ent, nfx->Joint(), true );
		nfx->SetOrigin( vec3_origin );
	} else {
		nfx->SetOrigin( (useOrigin) ? *useOrigin : ent->GetPhysics()->GetOrigin() );
		nfx->SetAxis( (useAxis) ? *useAxis : ent->GetPhysics()->GetAxis() );
	}

	// [EN] Translation of the original note above: never bind to world spawn. The world entity (gameLocal.world) represents the static world and does not move, so binding an effect to it is pointless and skipped.
	// [RU] Перевод исходного комментария выше: никогда не привязывать к спавну мира. Мировая сущность (gameLocal.world) представляет статичный мир и не движется, поэтому привязка эффекта к ней бессмысленна и пропускается.
	if ( bind ) {
		// never bind to world spawn
		if ( ent != gameLocal.world ) {
			nfx->Bind( ent, true );
		}
	}
	nfx->Show();
	return nfx;
}

/*
=================
idEntityFx::WriteToSnapshot
=================
*/
/*
=================
[EN] idEntityFx::WriteToSnapshot: writes the network state of the effect: physics snapshot, bind/master information, the DECL_FX declaration index remapped by ServerRemapDecl (-1 when no declaration is loaded) and the started time in milliseconds. The client uses these values to start the same effect locally and at the correct elapsed time.
     @param msg [EN] outgoing bit-message delta that receives the state.
                 [RU] исходящая дельта-битовое сообщение, куда пишется состояние.
[RU] idEntityFx::WriteToSnapshot: записывает сетевое состояние эффекта: снапшот физики, информацию о привязке/мастере, переназначенный сервером (ServerRemapDecl) индекс объявления DECL_FX (-1, если объявление не загружено) и время started в миллисекундах. Клиент по этим значениям запускает тот же эффект локально и с правильным прошедшим временем.
=================
*/
void idEntityFx::WriteToSnapshot( idBitMsgDelta &msg ) const {
	GetPhysics()->WriteToSnapshot( msg );
	WriteBindToSnapshot( msg );
	msg.WriteLong( ( fxEffect != NULL ) ? gameLocal.ServerRemapDecl( -1, DECL_FX, fxEffect->Index() ) : -1 );
	msg.WriteLong( started );
}

/*
=================
idEntityFx::ReadFromSnapshot
=================
*/
/*
=================
[EN] idEntityFx::ReadFromSnapshot: reads the state written by WriteToSnapshot and starts the effect late on a client if needed. If the remapped declaration index is valid, start_time > 0, no declaration is loaded yet (fxEffect == NULL) and started < 0: reads spawnarg "effect_lapse" (milliseconds, default 1000); if gameLocal.time - start_time exceeds it the effect is too old and is skipped completely by setting started = 0 (this also prevents later attempts). Otherwise resolves the declaration via declManager->DeclByIndex(DECL_FX, fx_index) (fatal error "FX at index %d not found" when missing), stores it in fxEffect, calls Setup(fx->GetName()) and Start(start_time).
     @param msg [EN] incoming bit-message delta carrying the server state.
                 [RU] входящая дельта-битовое сообщение с состоянием сервера.
[RU] idEntityFx::ReadFromSnapshot: читает состояние из WriteToSnapshot и при необходимости запускает эффект на клиенте с опозданием. Если переназначенный индекс объявления валиден, start_time > 0, объявление ещё не загружено (fxEffect == NULL) и started < 0: читается spawnarg "effect_lapse" (миллисекунды, по умолчанию 1000); если gameLocal.time - start_time превышает его, эффект слишком стар и полностью пропускается установкой started = 0 (это же блокирует последующие попытки). Иначе объявление находится через declManager->DeclByIndex(DECL_FX, fx_index) (фатальная ошибка "FX at index %d not found" при отсутствии), записывается в fxEffect, вызываются Setup(fx->GetName()) и Start(start_time).
=================
*/
void idEntityFx::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	// [EN] fx_index: client-remapped DECL_FX index (-1 = none); start_time: server effect start time in ms; max_lapse: allowed delay from spawnarg "effect_lapse" in ms.
	// [RU] fx_index: переназначенный на клиенте индекс DECL_FX (-1 — нет); start_time: серверное время старта эффекта в мс; max_lapse: допустимое опоздание из spawnarg "effect_lapse" в мс.
	int fx_index, start_time, max_lapse;

	GetPhysics()->ReadFromSnapshot( msg );
	ReadBindFromSnapshot( msg );
	fx_index = gameLocal.ClientRemapDecl( DECL_FX, msg.ReadLong() );
	start_time = msg.ReadLong();

	// [EN] Only start if the server sent a real effect, it is not already loaded/running locally (fxEffect NULL and started < 0), and the start time is positive (0 means not started). Translation of the original note below: too late, skip the effect completely.
	// [RU] Запускаем, только если сервер прислал реальный эффект, он ещё не загружен/не запущен локально (fxEffect NULL и started < 0) и время старта положительно (0 — не запущено). Перевод исходного комментария ниже: слишком поздно — полностью пропускаем эффект.
	if ( fx_index != -1 && start_time > 0 && !fxEffect && started < 0 ) {
		spawnArgs.GetInt( "effect_lapse", "1000", max_lapse );
		if ( gameLocal.time - start_time > max_lapse ) {
			// too late, skip the effect completely
			started = 0;
			return;
		}
		// [EN] fx: declaration resolved by index; a missing declaration is a fatal game error in the original code. Setup(fx->GetName()) sets started = 0 and prepares actions, then Start(start_time) sets the server start time and arms all actions.
		// [RU] fx: объявление, найденное по индексу; отсутствие объявления — фатальная ошибка игры в оригинале. Setup(fx->GetName()) ставит started = 0 и готовит действия, затем Start(start_time) ставит серверное время старта и взводит все действия.
		const idDeclFX *fx = static_cast<const idDeclFX *>( declManager->DeclByIndex( DECL_FX, fx_index ) );
		if ( !fx ) {
			gameLocal.Error( "FX at index %d not found", fx_index );
		}
		fxEffect = fx;
		Setup( fx->GetName() );
		Start( start_time );
	}
}

/*
=================
idEntityFx::ClientPredictionThink
=================
*/
/*
=================
[EN] idEntityFx::ClientPredictionThink: per-frame update used on network clients for predicted entities. Run(gameLocal.time) is called only when gameLocal.isNewFrame is true (so the effect advances once per received server frame, not every rendered frame); physics and presentation always run.
[RU] idEntityFx::ClientPredictionThink: ежкадровое обновление предсказанных сущностей на сетевых клиентах. Run(gameLocal.time) вызывается только при gameLocal.isNewFrame (чтобы эффект продвигался один раз за принятый кадр сервера, а не каждый отрисованный кадр); физика и презентация выполняются всегда.
=================
*/
void idEntityFx::ClientPredictionThink( void ) {
	if ( gameLocal.isNewFrame ) { 
		Run( gameLocal.time ); 
	}
	RunPhysics();
	Present();
}

/*
===============================================================================

  idTeleporter
	
===============================================================================
*/

/*
===============================================================================

  [EN] idTeleporter: idEntityFx subclass that combines a visual FX declaration
       with a teleport. It overrides the FX action event EV_Fx_Action with
       Event_DoAction, which transports the activating entity to this entity's
       origin with yaw from spawnarg "angle".

  [RU] idTeleporter: наследник idEntityFx, совмещающий визуальный эффект FX с
       телепортом. Он переопределяет событие FX-действия EV_Fx_Action
       обработчиком Event_DoAction, который переносит активировавшую сущность в
       origin этой сущности с поворотом (yaw) из spawnarg "angle".

===============================================================================
*/
/*
================
[EN] CLASS_DECLARATION: registers idTeleporter (derived from idEntityFx) and maps EV_Fx_Action to Event_DoAction. Since the base Event_Trigger posts EV_Fx_Action to itself after fxActionDelay seconds, the teleport happens after that delay (allowing the visual effect to play first).
[RU] CLASS_DECLARATION: регистрирует idTeleporter (наследник idEntityFx) и привязывает EV_Fx_Action к Event_DoAction. Так как базовый Event_Trigger отправляет EV_Fx_Action самому себе через fxActionDelay секунд, телепорт происходит после этой задержки (визуальный эффект успевает начаться).
================
*/
CLASS_DECLARATION( idEntityFx, idTeleporter )
	EVENT( EV_Fx_Action,	idTeleporter::Event_DoAction )
END_CLASS

/*
================
idTeleporter::Event_DoAction
================
*/
/*
================
[EN] idTeleporter::Event_DoAction: handles EV_Fx_Action for a teleporter. Teleports the activator entity to this entity's physics origin with yaw = spawnarg "angle" (degrees) and no destination entity: activator->Teleport(GetPhysics()->GetOrigin(), idAngles(0, angle, 0), NULL). Original-code quirks: the local float angle is read but never used (the spawnarg is read a second time inside the idAngles constructor), and activator is dereferenced without a NULL check.
     @param activator [EN] entity that triggered the teleporter (forwarded from Event_Trigger); teleported to this entity.
                      [RU] сущность, активировавшая телепорт (передана из Event_Trigger); переносится к этой сущности.
[RU] idTeleporter::Event_DoAction: обрабатывает EV_Fx_Action для телепорта. Переносит сущность-активатор в физический origin этой сущности с yaw = spawnarg "angle" (градусы) и без сущности-приёмника: activator->Teleport(GetPhysics()->GetOrigin(), idAngles(0, angle, 0), NULL). Особенности оригинала: локальная float-переменная angle читается, но не используется (spawnarg читается второй раз в конструкторе idAngles), а activator разыменовывается без проверки на NULL.
================
*/
void idTeleporter::Event_DoAction( idEntity *activator ) {
	// [EN] angle: local copy of spawnarg "angle" in degrees; original dead store — it is never read before being overwritten by the idAngles temporary below.
	// [RU] angle: локальная копия spawnarg "angle" в градусах; мёртвая запись оригинала — переменная нигде не читается, ниже используется временный idAngles.
	float angle;

	angle = spawnArgs.GetFloat( "angle" );
	// [EN] a: temporary idAngles(0, angle, 0) = pure yaw rotation in degrees, spawnarg "angle" read again here; Teleport's third argument NULL means no destination entity/teleport trigger is notified here.
	// [RU] a: временные idAngles(0, angle, 0) = чистый поворот по yaw в градусах, spawnarg "angle" читается здесь заново; третий аргумент Teleport NULL означает, что сущность-приёмник/триггер телепорта здесь не передаётся.
	idAngles a( 0, spawnArgs.GetFloat( "angle" ), 0 );
	activator->Teleport( GetPhysics()->GetOrigin(), a, NULL );
}
