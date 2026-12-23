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

// [EN] Translation of the banner comment above: "SOUND".
// [RU] Перевод заголовочного комментария выше: «SOUND» (звук).

/*
===============================================================================

	[EN] File overview (Sound.cpp): implements idSound, the generic "speaker"
	     entity placed on maps to play a looping or one-shot sound shader
	     (sound declared in a .sndshader / sound shader asset). Its behaviour
	     is configured by spawnargs: "wait" (seconds between repeats; >0 makes
	     a timed speaker, 0 means manual toggling), "random" (extra random
	     0..random seconds added to each wait), "waitfortrigger" (parsed into
	     refSound: do not start until triggered), "move"/"rotate" (obsolete
	     shake parameters kept for compatibility), plus the usual sound keys
	     parsed by gameEdit->ParseSpawnArgsToRefSound (shader, volume, etc.).
	     It reacts to triggers (EV_Activate) and On/Off/timer events, can be
	     re-parsed at runtime/editor via UpdateChangeableSpawnArgs() and can
	     switch its shader via SetSound(). State is saved by Save()/Restore().
	     Quirks of the original: lastSoundVol/soundVol and shakeTranslate/
	     shakeRotate are legacy fields no longer used to shake or fade the
	     sound (only saved/loaded and checked for TH_THINK activation); Think()
	     has an unused idAngles local; SetSound()'s channel argument is ignored;
	     Event_Trigger()'s activator argument is ignored; the banner comment of
	     UpdateChangeableSpawnArgs() keeps the original misspelling "Changable".
	     Terms: spawnargs = map entity key/value settings; refSound = sound
	     description owned by idEntity (shader, emitter, origin, flags);
	     SND_CHANNEL_* = sound mixer channel selector; event = deferred method
	     call on the game event queue; TH_THINK/TH_UPDATEVISUALS = think flags.

	[RU] Обзор файла (Sound.cpp): реализует idSound — универсальную сущность-
	     «динамик» на карте, проигрывающую зацикленный или одноразовый звуковой
	     шейдер (звук из .sndshader / ассета звуковых шейдеров). Настраивается
	     spawnargs: "wait" (секунды между повторами; >0 — периодический динамик,
	     0 — ручное переключение), "random" (дополнительная случайная добавка
	     0..random секунд к каждому wait), "waitfortrigger" (разбирается в
	     refSound: не запускать до триггера), "move"/"rotate" (устаревшие
	     параметры тряски для совместимости), а также обычные звуковые ключи,
	     разбираемые gameEdit->ParseSpawnArgsToRefSound (шейдер, громкость и т.д.).
	     Реагирует на триггеры (EV_Activate) и события On/Off/таймера; может
	     переразбираться в рантайме/редакторе через UpdateChangeableSpawnArgs()
	     и менять шейдер через SetSound(). Состояние хранится Save()/Restore().
	     Особенности оригинала: lastSoundVol/soundVol и shakeTranslate/shakeRotate —
	     устаревшие поля, больше не управляющие тряской/затуханием звука (только
	     сохраняются/загружаются и проверяются для включения TH_THINK); в Think()
	     есть неиспользуемая локальная idAngles; аргумент channel в SetSound()
	     игнорируется; аргумент activator в Event_Trigger() игнорируется; в
	     баннере UpdateChangeableSpawnArgs() сохранена исходная опечатка "Changable".
	     Термины: spawnargs — пары «ключ-значение» сущности на карте; refSound —
	     описание звука в idEntity (шейдер, эмиттер, origin, флаги); SND_CHANNEL_* —
	     канал микшера; событие — отложенный вызов метода через очередь событий;
	     TH_THINK/TH_UPDATEVISUALS — флаги обновления сущности.

===============================================================================
*/
/*
===============================================================================

  SOUND

===============================================================================
*/

// [EN] Event definitions used by idSound: EV_Speaker_On ("On", no args),
//      EV_Speaker_Off ("Off", no args) and EV_Speaker_Timer ("<timer>", internal
//      angle-bracketed name, no args) - the periodic timer that replays the sound.
// [RU] Определения событий idSound: EV_Speaker_On ("On", без аргументов),
//      EV_Speaker_Off ("Off", без аргументов) и EV_Speaker_Timer ("<timer>",
//      внутреннее имя в угловых скобках, без аргументов) — периодический таймер,
//      повторяющий звук.
const idEventDef EV_Speaker_On( "On", NULL );
const idEventDef EV_Speaker_Off( "Off", NULL );
const idEventDef EV_Speaker_Timer( "<timer>", NULL );

// [EN] CLASS_DECLARATION / END_CLASS register idSound as an idEntity subclass in
//      Doom 3's runtime class system and map events to handlers: EV_Activate ->
//      Event_Trigger, EV_Speaker_On -> Event_On, EV_Speaker_Off -> Event_Off,
//      EV_Speaker_Timer -> Event_Timer.
// [RU] CLASS_DECLARATION / END_CLASS регистрируют idSound как наследника idEntity
//      в системе классов Doom 3 и сопоставляют события обработчикам: EV_Activate ->
//      Event_Trigger, EV_Speaker_On -> Event_On, EV_Speaker_Off -> Event_Off,
//      EV_Speaker_Timer -> Event_Timer.
CLASS_DECLARATION( idEntity, idSound )
	EVENT( EV_Activate,				idSound::Event_Trigger )
	EVENT( EV_Speaker_On,			idSound::Event_On )
	EVENT( EV_Speaker_Off,			idSound::Event_Off )
	EVENT( EV_Speaker_Timer,		idSound::Event_Timer )
END_CLASS


/*
================
idSound::idSound
================
*/
/*
====================
[EN] idSound::idSound: constructor. Initialises the speaker state:
       lastSoundVol, soundVol - legacy volume trackers (0.0; no longer used);
       shakeTranslate (vec3) / shakeRotate (idAngles) - legacy shake offsets
         (zeroed; no longer animate anything);
       random - extra random delay in seconds (spawnarg "random");
       wait - base repeat delay in seconds (spawnarg "wait");
       timerOn - whether EV_Speaker_Timer is currently scheduled (false);
       playingUntilTime - gameLocal.time in ms until which the sound plays (0).
     The inherited refSound (shader/emitter/flags) is set up later in Spawn().
     @return [EN] none (constructor).
     @return [RU] нет (конструктор).
[RU] idSound::idSound: конструктор. Инициализирует состояние динамика:
       lastSoundVol, soundVol — устаревшие отслеживатели громкости (0.0; не
         используются);
       shakeTranslate (vec3) / shakeRotate (idAngles) — устаревшие смещения
         тряски (обнулены; больше ничего не анимируют);
       random — добавочная случайная задержка в секундах (spawnarg "random");
       wait — базовый интервал повтора в секундах (spawnarg "wait");
       timerOn — запланировано ли сейчас EV_Speaker_Timer (false);
       playingUntilTime — gameLocal.time в мс, до которого играет звук (0).
     Унаследованный refSound (шейдер/эмиттер/флаги) настраивается позже в Spawn().
====================
*/
idSound::idSound( void ) {
	lastSoundVol = 0.0f;
	soundVol = 0.0f;
	shakeTranslate.Zero();
	shakeRotate.Zero();
	random = 0.0f;
	wait = 0.0f;
	timerOn = false;
	playingUntilTime = 0;
}

/*
================
idSound::Save
================
*/
/*
====================
[EN] idSound::Save: writes the speaker's runtime state to a savegame:
     lastSoundVol, soundVol (legacy floats), random (seconds), wait (seconds),
     timerOn (bool), shakeTranslate (vec3), shakeRotate (idAngles),
     playingUntilTime (gameLocal.time ms deadline). Note refSound itself is
     restored separately through idEntity's save data/spawnargs.
     @param savefile [EN] savegame writer supplied by the engine.
     @param savefile [RU] объект записи сохранения, переданный движком.
[RU] idSound::Save: записывает состояние динамика в сохранение:
     lastSoundVol, soundVol (устаревшие float), random (секунды), wait
     (секунды), timerOn (bool), shakeTranslate (vec3), shakeRotate (idAngles),
     playingUntilTime (дедлайн в мс по gameLocal.time). Сам refSound
     восстанавливается отдельно через данные/spawnargs idEntity.
====================
*/
void idSound::Save( idSaveGame *savefile ) const {
	savefile->WriteFloat( lastSoundVol );
	savefile->WriteFloat( soundVol );
	savefile->WriteFloat( random );
	savefile->WriteFloat( wait );
	savefile->WriteBool( timerOn );
	savefile->WriteVec3( shakeTranslate );
	savefile->WriteAngles( shakeRotate );
	savefile->WriteInt( playingUntilTime );
}

/*
================
idSound::Restore
================
*/
/*
====================
[EN] idSound::Restore: reads back, in the same order as Save(), lastSoundVol,
     soundVol, random, wait, timerOn, shakeTranslate, shakeRotate and
     playingUntilTime. Note that a saved true timerOn is not re-posted here;
     it only reflects the saved flag (quirk of the original, left as is).
     @param savefile [EN] savegame reader supplied by the engine.
     @param savefile [RU] объект чтения сохранения, переданный движком.
[RU] idSound::Restore: читает в том же порядке, что и Save(), lastSoundVol,
     soundVol, random, wait, timerOn, shakeTranslate, shakeRotate и
     playingUntilTime. Сохранённый timerOn == true здесь не перезапускает
     событие таймера — восстанавливается только сам флаг (особенность оригинала).
====================
*/
void idSound::Restore( idRestoreGame *savefile ) {
	savefile->ReadFloat( lastSoundVol );
	savefile->ReadFloat( soundVol );
	savefile->ReadFloat( random );
	savefile->ReadFloat( wait );
	savefile->ReadBool( timerOn );
	savefile->ReadVec3( shakeTranslate );
	savefile->ReadAngles( shakeRotate );
	savefile->ReadInt( playingUntilTime );
}

/*
================
idSound::Spawn
================
*/
/*
====================
[EN] idSound::Spawn: initialises the speaker from its map spawnargs.
     Reads "move" into shakeTranslate (vec3, default 0 0 0), "rotate" into
     shakeRotate (angles, default 0 0 0), "random" (float seconds, default 0)
     and "wait" (float seconds, default 0). If wait > 0 and random >= wait it
     clamps random to wait - 0.001 and warns (so the random spread covers the
     whole interval at most once). Resets legacy soundVol/lastSoundVol to 0.
     If shakeRotate != ang_zero or shakeTranslate != vec3_zero it activates
     TH_THINK (legacy behavior: these fields are no longer used by Think, so
     this only makes the entity think/run physics each frame). If the sound is
     NOT waitfortrigger and wait > 0, sets timerOn=true and posts
     EV_Speaker_Timer after wait + CRandomFloat()*random seconds; otherwise
     timerOn=false (sound starts elsewhere via trigger/UpdateChangeableSpawnArgs).
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSound::Spawn: инициализирует динамик по spawnargs карты.
     Читает "move" в shakeTranslate (vec3, по умолчанию 0 0 0), "rotate" в
     shakeRotate (углы, 0 0 0), "random" (float, секунды, 0) и "wait" (float,
     секунды, 0). Если wait > 0 и random >= wait, ограничивает random до
     wait - 0.001 и предупреждает (случайный разброс не больше интервала).
     Сбрасывает устаревшие soundVol/lastSoundVol в 0. Если shakeRotate !=
     ang_zero или shakeTranslate != vec3_zero — включает TH_THINK (наследие:
     Think() эти поля больше не использует, так что сущность просто считает
     физику каждый кадр). Если звук не waitfortrigger и wait > 0 — ставит
     timerOn=true и откладывает EV_Speaker_Timer через wait +
     CRandomFloat()*random секунд; иначе timerOn=false (запуск идёт через
     триггер/UpdateChangeableSpawnArgs).
====================
*/
void idSound::Spawn( void ) {
	// [EN] move/rotate: legacy shake translation (world units) and rotation (angles) spawnargs, saved/restored but no longer applied to the sound; random/wait are delays in seconds.
	// [RU] move/rotate: устаревшие spawnargs тряски — смещение (мировые юниты) и поворот (углы); сохраняются/загружаются, но к звуку больше не применяются; random/wait — задержки в секундах.
	spawnArgs.GetVector( "move", "0 0 0", shakeTranslate );
	spawnArgs.GetAngles( "rotate", "0 0 0", shakeRotate );
	spawnArgs.GetFloat( "random", "0", random );
	spawnArgs.GetFloat( "wait", "0", wait );

	// [EN] Clamp the random spread strictly below the base wait: WARNING is written to the console with entity name and origin; random is stored as wait - 0.001 seconds.
	// [RU] Ограничиваем разброс строго меньше базового wait: предупреждение пишется в консоль с именем сущности и origin; random становится wait - 0.001 секунд.
	if ( ( wait > 0.0f ) && ( random >= wait ) ) {
		random = wait - 0.001;
		gameLocal.Warning( "speaker '%s' at (%s) has random >= wait", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );
	}

	// [EN] Legacy volume fields (lastSoundVol/soundVol) are only reset and persisted; no volume logic remains in this file.
	// [RU] Устаревшие поля громкости (lastSoundVol/soundVol) только сбрасываются и сохраняются; логики громкости в этом файле больше нет.
	soundVol		= 0.0f;
	lastSoundVol	= 0.0f;

	// [EN] Non-zero legacy shake args enable TH_THINK, making idEntity::Think call this entity's Think()/RunPhysics(). ang_zero = zero angles, vec3_zero = zero vector constants from idlib.
	// [RU] Ненулевые устаревшие параметры тряски включают TH_THINK, и idEntity::Think вызывает Think()/RunPhysics() этой сущности. ang_zero — нулевые углы, vec3_zero — нулевой вектор из idlib.
	if ( ( shakeRotate != ang_zero ) || ( shakeTranslate != vec3_zero ) ) {
		BecomeActive( TH_THINK );
	}

	// [EN] refSound.waitfortrigger: parsed by ParseSpawnArgsToRefSound; if true the sound stays silent until explicitly triggered/On. Otherwise a periodic timer is scheduled: timerOn = true and first replay in wait + [0, random) seconds (PostEventSec). gameLocal.random.CRandomFloat() returns a random float, multiplied by random.
	// [RU] refSound.waitfortrigger: разбирается ParseSpawnArgsToRefSound; если true, звук молчит до явного триггера/On. Иначе ставится периодический таймер: timerOn = true и первый повтор через wait + [0, random) секунд (PostEventSec). gameLocal.random.CRandomFloat() — случайный float, умножается на random.
	if ( !refSound.waitfortrigger && ( wait > 0.0f ) ) {
		timerOn = true;
		PostEventSec( &EV_Speaker_Timer, wait + gameLocal.random.CRandomFloat() * random );
	} else {
		timerOn = false;
	}
}

/*
================
idSound::Event_Trigger

this will toggle the idle idSound on and off
================
*/
// [EN] Translation of the existing comment above: "this will toggle the idle
//      idSound on and off" - an activation trigger flips the speaker between
//      playing and silent.
// [RU] Перевод существующего комментария выше: «this will toggle the idle
//      idSound on and off» — активация переключает динамик между игрой и тишиной.

/*
====================
[EN] idSound::Event_Trigger: handles EV_Activate (entity triggered by the player,
     a button, script, etc.). Two modes:
       wait > 0: a periodic speaker. If the timer is on (timerOn), it turns the
         timer off and cancels EV_Speaker_Timer (note: does NOT stop a sound
         already playing - quirk); otherwise turns it back on, calls
         DoSound(true) immediately and schedules EV_Speaker_Timer after
         wait + CRandomFloat()*random seconds.
       wait == 0: a manual toggle. In multiplayer (predicted clients) it uses
         refSound.referenceSound && gameLocal.time < playingUntilTime as the
         "is playing" test and calls DoSound(false) to stop or DoSound(true) to
         start; in single player it checks referenceSound->CurrentlyPlaying()
         instead. In both cases the emitter is toggled on/off.
     @param activator [EN] entity that triggered this speaker (unused here).
     @param activator [RU] сущность, активировавшая динамик (здесь не используется).
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSound::Event_Trigger: обработчик EV_Activate (сущность активирована
     игроком, кнопкой, скриптом и т.д.). Два режима:
       wait > 0: периодический динамик. Если таймер включён (timerOn) — выключаем
         его и отменяем EV_Speaker_Timer (примечание: уже играющий звук НЕ
         останавливается — особенность); иначе включаем, сразу вызываем
         DoSound(true) и ставим EV_Speaker_Timer через wait +
         CRandomFloat()*random секунд.
       wait == 0: ручное переключение. В мультиплеере (предсказанные клиенты)
         признак «играет» — refSound.referenceSound && gameLocal.time <
         playingUntilTime; вызывается DoSound(false) (стоп) или DoSound(true)
         (старт). В одиночной игре проверяется referenceSound->CurrentlyPlaying().
         В обоих случаях эмиттер переключается вкл/выкл.
====================
*/
void idSound::Event_Trigger( idEntity *activator ) {
	// [EN] wait (seconds) > 0 selects periodic mode; timerOn records whether the timer event is scheduled. CRandomFloat() * random adds the random spread from spawnarg "random".
	// [RU] wait (секунды) > 0 — периодический режим; timerOn помнит, запланировано ли событие таймера. CRandomFloat() * random добавляет случайный разброс из spawnarg "random".
	if ( wait > 0.0f ) {
		if ( timerOn ) {
			timerOn = false;
			CancelEvents( &EV_Speaker_Timer );
		} else {
			timerOn = true;
			DoSound( true );
			PostEventSec( &EV_Speaker_Timer, wait + gameLocal.random.CRandomFloat() * random );
		}
	} else {
	// [EN] Multiplayer branch: predicted clients cannot query the local emitter reliably, so playback state is inferred from the network time deadline playingUntilTime (set by DoSound/StartSoundShader in ms). Single-player branch below asks the emitter directly.
	// [RU] Ветка мультиплеера: предсказанным клиентам нельзя надёжно опросить локальный эмиттер, поэтому состояние определяется по сетевому дедлайну playingUntilTime (ставится DoSound/StartSoundShader в мс). Ветка одиночной игры ниже спрашивает сам эмиттер.
		if ( gameLocal.isMultiplayer ) {
			if ( refSound.referenceSound && ( gameLocal.time < playingUntilTime ) ) {
				DoSound( false );
			} else {
				DoSound( true );
			}
		} else {
	// [EN] referenceSound is the current idSoundEmitter (allocated on demand by StartSoundShader; freed by FreeSoundEmitter). CurrentlyPlaying() reports whether any sound is still active on it. DoSound(false) stops all channels, DoSound(true) restarts the shader.
	// [RU] referenceSound — текущий idSoundEmitter (создаётся по необходимости в StartSoundShader; освобождается FreeSoundEmitter). CurrentlyPlaying() сообщает, активен ли на нём звук. DoSound(false) глушит все каналы, DoSound(true) заново запускает шейдер.
			if ( refSound.referenceSound && refSound.referenceSound->CurrentlyPlaying() ) {
				DoSound( false );
			} else {
				DoSound( true );
			}
		}
	}
}

/*
================
idSound::Event_Timer
================
*/
/*
====================
[EN] idSound::Event_Timer: periodic replay callback. Starts the sound again via
     DoSound(true) and reschedules itself after wait + CRandomFloat()*random
     seconds. Only scheduled while wait > 0 and triggered/timerOn.
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSound::Event_Timer: обработчик периодического повтора. Заново запускает
     звук через DoSound(true) и перепланирует себя через wait +
     CRandomFloat()*random секунд. Ставится только при wait > 0 и
     запущенном/включённом таймере.
====================
*/
void idSound::Event_Timer( void ) {
	// [EN] DoSound(true) starts refSound.shader on SND_CHANNEL_ANY; the next event time uses the same wait + random spread formula as Spawn/Event_Trigger.
	// [RU] DoSound(true) запускает refSound.shader на SND_CHANNEL_ANY; время следующего события считается по той же формуле wait + случайный разброс, что в Spawn/Event_Trigger.
	DoSound( true );
	PostEventSec( &EV_Speaker_Timer, wait + gameLocal.random.CRandomFloat() * random );
}

/*
================
idSound::Think
================
*/
/*
====================
[EN] idSound::Think: per-frame update when the entity thinks. Declares an
     unused local idAngles ang (original dead local), calls RunPhysics() so the
     entity's physics object is updated, and clears TH_UPDATEVISUALS because
     idSound never calls Present() (it has no own visual model to push to the
     renderer; the sound emitter is updated through the sound system instead).
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSound::Think: обновление каждый кадр, когда сущность «думает». Объявляет
     неиспользуемую локальную idAngles ang (мёртвая переменная оригинала),
     вызывает RunPhysics() для обновления физического объекта и снимает
     TH_UPDATEVISUALS, т.к. idSound никогда не вызывает Present() (своей
     визуальной модели у него нет; звуковой эмиттер обновляется через звуковую
     систему).
====================
*/
void idSound::Think( void ) {
	// [EN] ang: declared but never used anywhere in Think() (original leftover; harmless).
	// [RU] ang: объявлена, но нигде в Think() не используется (наследие оригинала; безвредно).
	idAngles	ang;

	// [EN] Translation of the comment above: run the physics object attached to this entity (idEntity::RunPhysics).
	// [RU] Перевод комментария выше: обновить физический объект сущности (idEntity::RunPhysics).
	// run physics
	RunPhysics();

	// [EN] Translation of the comment above: remove TH_UPDATEVISUALS (bit 8) because idSound never presents a renderEntity; leaving the bit would keep the entity active needlessly.
	// [RU] Перевод комментария выше: снять TH_UPDATEVISUALS (бит 8), т.к. idSound не представляет renderEntity; иначе сущность оставалась бы активной зря.
	// clear out our update visuals think flag since we never call Present
	BecomeInactive( TH_UPDATEVISUALS );
}

/*
===============
idSound::UpdateChangableSpawnArgs
===============
*/
/*
====================
[EN] idSound::UpdateChangeableSpawnArgs: re-applies spawnargs at runtime and in
     the editor. (The banner above keeps the original typo "Changable".) First
     calls idEntity::UpdateChangeableSpawnArgs(source) for base fields. When
     source != NULL: frees the current sound emitter (FreeSoundEmitter(true)),
     copies *source into spawnArgs, temporarily saves refSound.referenceSound,
     re-parses refSound from spawnArgs via gameEdit->ParseSpawnArgsToRefSound,
     then puts the saved emitter pointer back. Recomputes refSound.origin:
     if GetPhysicsToSoundTransform(origin, axis) returns true (entity-specific
     sound offset/orientation), origin = physics origin + offset*axis; otherwise
     just the physics origin. Re-reads "random" and "wait" (seconds) with the
     same random >= wait clamp/warning as Spawn. Finally, if not waitfortrigger:
       wait > 0 -> timerOn=true, DoSound(false) [stops current sound],
         cancels old EV_Speaker_Timer and schedules a new one after
         wait + CRandomFloat()*random seconds;
       else if the emitter is not currently playing -> DoSound(true),
         timerOn=false (start it now).
     @param source [EN] dictionary of new spawnargs to apply, or NULL to skip
     the re-parse (only the base idEntity fields are updated then).
     @param source [RU] словарь новых spawnargs для применения или NULL, чтобы
     пропустить переразбор (тогда обновляются только базовые поля idEntity).
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSound::UpdateChangeableSpawnArgs: заново применяет spawnargs в рантайме и
     редакторе. (В баннере выше сохранена исходная опечатка "Changable".) Сначала
     вызывает idEntity::UpdateChangeableSpawnArgs(source) для базовых полей. При
     source != NULL: освобождает текущий звуковой эмиттер (FreeSoundEmitter(true)),
     копирует *source в spawnArgs, временно сохраняет refSound.referenceSound,
     заново разбирает refSound из spawnArgs через
     gameEdit->ParseSpawnArgsToRefSound и возвращает указатель эмиттера на место.
     Пересчитывает refSound.origin: если GetPhysicsToSoundTransform(origin, axis)
     вернул true (собственное смещение/ориентация звука сущности), origin =
     origin физики + offset*axis; иначе просто origin физики. Заново читает
     "random" и "wait" (секунды) с той же проверкой random >= wait, что в Spawn.
     В конце, если не waitfortrigger:
       wait > 0 -> timerOn=true, DoSound(false) [останавливает звук], отмена
         старого EV_Speaker_Timer и новый через wait + CRandomFloat()*random с;
       иначе если эмиттер сейчас не играет -> DoSound(true), timerOn=false
         (запуск сразу).
====================
*/
void idSound::UpdateChangeableSpawnArgs( const idDict *source ) {

	// [EN] Base class updates common changeable fields (model, origin etc.). The remainder of this method runs only when new args are provided (source non-NULL).
	// [RU] Базовый класс обновляет общие изменяемые поля (модель, origin и т.д.). Остальная часть метода выполняется только при переданных новых аргументах (source != NULL).
	idEntity::UpdateChangeableSpawnArgs( source );

	if ( source ) {
		FreeSoundEmitter( true );
	// [EN] Replace this entity's spawnargs with the source dictionary, remember the existing sound emitter in saveRef because parsing refSound would otherwise lose/overwrite the pointer.
	// [RU] Заменяем spawnargs сущности словарём source, сохраняем текущий эмиттер в saveRef, т.к. разбор refSound иначе потерял/перезаписал бы указатель.
		spawnArgs.Copy( *source );
		idSoundEmitter *saveRef = refSound.referenceSound;
		gameEdit->ParseSpawnArgsToRefSound( &spawnArgs, &refSound );
		refSound.referenceSound = saveRef;

		idVec3 origin;
		idMat3 axis;

	// [EN] GetPhysicsToSoundTransform lets subclasses (e.g. idLight) place the sound source relative to the physics pose; if false the emitter sits at the physics origin. Both origin and axis are local outputs.
	// [RU] GetPhysicsToSoundTransform позволяет наследникам (например, idLight) задать положение источника звука относительно физики; если false — эмиттер в origin физики. origin и axis — локальные выходы.
		if ( GetPhysicsToSoundTransform( origin, axis ) ) {
			refSound.origin = GetPhysics()->GetOrigin() + origin * axis;
		} else {
			refSound.origin = GetPhysics()->GetOrigin();
		}

	// [EN] random/wait in seconds; clamp random to wait - 0.001 and warn when wait > 0 and random >= wait (same as Spawn).
	// [RU] random/wait в секундах; при wait > 0 и random >= wait ограничиваем random до wait - 0.001 и предупреждаем (как в Spawn).
		spawnArgs.GetFloat( "random", "0", random );
		spawnArgs.GetFloat( "wait", "0", wait );

		if ( ( wait > 0.0f ) && ( random >= wait ) ) {
			random = wait - 0.001;
			gameLocal.Warning( "speaker '%s' at (%s) has random >= wait", name.c_str(), GetPhysics()->GetOrigin().ToString(0) );
		}

	// [EN] waitfortrigger true means the sound waits for an explicit trigger, so no timer/auto-start is set up. Quirk: DoSound(false) explicitly stops any current sound before scheduling the next timer tick; CancelEvents removes a possibly pending timer to avoid duplicates.
	// [RU] waitfortrigger == true означает ожидание явного триггера, поэтому таймер/автозапуск не настраиваются. Особенность: DoSound(false) явно глушит текущий звук перед планированием следующего тика; CancelEvents убирает возможный старый таймер, чтобы не было дублей.
		if ( !refSound.waitfortrigger && ( wait > 0.0f ) ) {
			timerOn = true;
			DoSound( false );
			CancelEvents( &EV_Speaker_Timer );
			PostEventSec( &EV_Speaker_Timer, wait + gameLocal.random.CRandomFloat() * random );
	// [EN] Translation of the comment below: start the shader immediately if it is not waitForTrigger and nothing is playing on the emitter yet (only possible in this branch when wait == 0; timerOn set false).
	// [RU] Перевод комментария ниже: запустить шейдер сразу, если не waitForTrigger и на эмиттере ещё ничего не играет (в этой ветке возможно только при wait == 0; timerOn сбрасывается в false).
		} else  if ( !refSound.waitfortrigger && !(refSound.referenceSound && refSound.referenceSound->CurrentlyPlaying() ) ) {
			// start it if it isn't already playing, and we aren't waitForTrigger
			DoSound( true );
			timerOn = false;
		}
	}
}

/*
===============
idSound::SetSound
===============
*/
/*
====================
[EN] idSound::SetSound: switches the speaker to the sound shader named `sound`.
     Looks it up with declManager->FindSound(sound). If the found shader differs
     from refSound.shader, frees the current sound emitter first
     (FreeSoundEmitter(true)). Then re-parses refSound from the entity's spawnargs
     (gameEdit->ParseSpawnArgsToRefSound), assigns the new shader pointer, and if
     the sound is not waitfortrigger and the emitter is not already playing,
     starts it via DoSound(true). ORIGINAL QUIRK: the `channel` parameter is never
     used - the sound is always started on SND_CHANNEL_ANY.
     @param sound [EN] name of the sound shader asset to play (looked up in the
     declaration manager; an unknown name yields no shader and playback fails).
     @param sound [RU] имя ассета звукового шейдера (ищется в менеджере
     деклараций; неизвестное имя даёт пустой шейдер и звук не запустится).
     @param channel [EN] requested sound channel - IGNORED by this implementation.
     @param channel [RU] запрошенный звуковой канал — ИГНОРИРУЕТСЯ реализацией.
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSound::SetSound: переключает динамик на звуковой шейдер с именем `sound`.
     Ищет его через declManager->FindSound(sound). Если найденный шейдер
     отличается от refSound.shader, сначала освобождает текущий эмиттер
     (FreeSoundEmitter(true)). Затем заново разбирает refSound из spawnargs
     сущности (gameEdit->ParseSpawnArgsToRefSound), назначает новый шейдер и,
     если звук не waitfortrigger и эмиттер ещё не играет, запускает его через
     DoSound(true). ОСОБЕННОСТЬ ОРИГИНАЛА: параметр `channel` нигде не
     используется — звук всегда запускается на SND_CHANNEL_ANY.
====================
*/
void idSound::SetSound( const char *sound, int channel ) {
	// [EN] shader: resolved sound shader declaration (declManager is the global declaration manager for materials/sounds/models). If the shader changes, drop the old emitter so it is recreated with the new sound.
	// [RU] shader: найденная декларация звукового шейдера (declManager — глобальный менеджер деклараций материалов/звуков/моделей). При смене шейдера старый эмиттер удаляется, чтобы пересоздаться под новый звук.
	const idSoundShader *shader = declManager->FindSound( sound );
	if ( shader != refSound.shader ) {
		FreeSoundEmitter( true );
	}
	gameEdit->ParseSpawnArgsToRefSound(&spawnArgs, &refSound);
	refSound.shader = shader;
	// [EN] Translation of the comment above: ParseSpawnArgsToRefSound resets refSound fields from spawnArgs; refSound.shader is then overwritten with the explicitly requested shader. Start playback only when allowed (not waitfortrigger) and not already playing.
	// [RU] Перевод комментария выше: ParseSpawnArgsToRefSound сбрасывает поля refSound из spawnArgs; затем refSound.shader перезаписывается явно запрошенным шейдером. Запускаем звук только если разрешено (не waitfortrigger) и он ещё не играет.
	// start it if it isn't already playing, and we aren't waitForTrigger
	if ( !refSound.waitfortrigger && !(refSound.referenceSound && refSound.referenceSound->CurrentlyPlaying() ) ) {
		DoSound( true );
	}
}

/*
================
idSound::DoSound
================
*/
/*
====================
[EN] idSound::DoSound: low-level play/stop helper used by all other idSound
     methods. If play is true, starts refSound.shader via
     StartSoundShader(shader, SND_CHANNEL_ANY, refSound.parms.soundShaderFlags,
     true, &playingUntilTime): SND_CHANNEL_ANY picks a free/any channel,
     soundShaderFlags are shader flags parsed from spawnargs, broadcast=true means
     the start is replicated from server to clients, and the last argument receives
     the sound's duration in milliseconds. Because StartSoundShader writes a
     duration and not an absolute time, gameLocal.time is added so
     playingUntilTime becomes the game-time deadline used by Event_Trigger's
     multiplayer prediction check. If play is false, stops every channel
     (SND_CHANNEL_ANY, broadcast=true) and resets playingUntilTime to 0.
     @param play [EN] true to start the sound, false to stop it.
     @param play [RU] true — запустить звук, false — остановить.
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSound::DoSound: низкоуровневый помощник запуска/остановки, используемый
     остальными методами idSound. При play == true запускает refSound.shader
     через StartSoundShader(shader, SND_CHANNEL_ANY, refSound.parms.soundShaderFlags,
     true, &playingUntilTime): SND_CHANNEL_ANY — любой свободный канал,
     soundShaderFlags — флаги шейдера из spawnargs, broadcast=true — рассылка
     старта с сервера клиентам, последний аргумент получает длительность звука
     в миллисекундах. StartSoundShader пишет длительность, а не абсолютное время,
     поэтому прибавляется gameLocal.time, и playingUntilTime становится
     дедлайном по игровому времени для проверки предсказания в Event_Trigger.
     При play == false останавливает все каналы (SND_CHANNEL_ANY,
     broadcast=true) и сбрасывает playingUntilTime в 0.
====================
*/
void idSound::DoSound( bool play ) {
	if ( play ) {
	// [EN] During the call playingUntilTime receives the sound length in ms; the next line converts it into an absolute gameLocal.time deadline. Null shader is handled inside StartSoundShader (returns false without starting).
	// [RU] Во время вызова playingUntilTime получает длину звука в мс; следующая строка превращает её в абсолютный дедлайн по gameLocal.time. Нулевой шейдер обрабатывается внутри StartSoundShader (возвращает false, не запуская).
		StartSoundShader( refSound.shader, SND_CHANNEL_ANY, refSound.parms.soundShaderFlags, true, &playingUntilTime );
		playingUntilTime += gameLocal.time;
	} else {
	// [EN] Stop all channels and broadcast the stop to clients; clear the play deadline so multiplayer toggling knows nothing is playing.
	// [RU] Остановить все каналы и разослать остановку клиентам; сбросить дедлайн, чтобы переключатель в мультиплеере знал, что ничего не играет.
		StopSound( SND_CHANNEL_ANY, true );
		playingUntilTime = 0;
	}
}

/*
================
idSound::Event_On
================
*/
/*
====================
[EN] idSound::Event_On: handler for EV_Speaker_On. If wait > 0 (periodic
     speaker) turns timerOn on and schedules EV_Speaker_Timer after
     wait + CRandomFloat()*random seconds; then always starts the sound with
     DoSound(true) (so even a timed speaker begins immediately, and the first
     timer tick comes later).
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSound::Event_On: обработчик EV_Speaker_On. При wait > 0 (периодический
     динамик) включает timerOn и ставит EV_Speaker_Timer через wait +
     CRandomFloat()*random секунд; затем всегда запускает звук через
     DoSound(true) (даже периодический динамик начинает сразу, а первый тик
     таймера приходит позже).
====================
*/
void idSound::Event_On( void ) {
	// [EN] Periodic mode: schedule the repeating timer event. Note Event_On does not cancel an already pending timer, so repeated On calls can add extra timer chains (original behavior).
	// [RU] Периодический режим: планируем повторяющееся событие таймера. Event_On не отменяет уже запланированный таймер, поэтому повторные On могут добавить лишние цепочки (поведение оригинала).
	if ( wait > 0.0f ) {
		timerOn = true;
		PostEventSec( &EV_Speaker_Timer, wait + gameLocal.random.CRandomFloat() * random );
	}
	DoSound( true );
}

/*
================
idSound::Event_Off
================
*/
/*
====================
[EN] idSound::Event_Off: handler for EV_Speaker_Off. If a timer is active
     (timerOn), clears timerOn and cancels EV_Speaker_Timer; then stops the
     sound with DoSound(false).
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSound::Event_Off: обработчик EV_Speaker_Off. Если таймер активен
     (timerOn), сбрасывает timerOn и отменяет EV_Speaker_Timer; затем
     останавливает звук через DoSound(false).
====================
*/
void idSound::Event_Off( void ) {
	// [EN] CancelEvents removes pending EV_Speaker_Timer posts from the event queue; DoSound(false) stops all channels and resets playingUntilTime.
	// [RU] CancelEvents убирает отложенные EV_Speaker_Timer из очереди событий; DoSound(false) глушит все каналы и сбрасывает playingUntilTime.
	if ( timerOn ) {
		timerOn = false;
		CancelEvents( &EV_Speaker_Timer );
	}
	DoSound( false );
}

/*
===============
idSound::ShowEditingDialog
===============
*/
/*
====================
[EN] idSound::ShowEditingDialog: editor hook (bound to entity editing in the
     Radiant/editor integration): opens the sound editing tool dialog
     (EDITOR_SOUND) with this entity's spawnargs via common->InitTool
     (common is the global engine/Common services object).
     @return [EN] none (void).
     @return [RU] нет (void).
[RU] idSound::ShowEditingDialog: хук редактора (привязка редактирования
     сущности в интеграции с Radiant/редактором): открывает диалог редактора
     звука (EDITOR_SOUND) со spawnargs этой сущности через common->InitTool
     (common — глобальный объект сервисов движка Common).
====================
*/
void idSound::ShowEditingDialog( void ) {
	common->InitTool( EDITOR_SOUND, &spawnArgs );
}

