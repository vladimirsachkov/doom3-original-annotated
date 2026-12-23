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

#ifndef __GAME_SOUND_H__
#define __GAME_SOUND_H__

/*
================================================================================

[EN] File overview (Sound.h): declares idSound, the generic 'speaker' sound emitter
     entity placed on the map. It inherits idEntity's sound emitter interface
     (refSound, parsed from spawnargs) and adds speaker behavior: optional periodic
     timed playback (wait/random), idle toggle on trigger (EV_Activate), script
     events ON/OFF/TIMER, SetSound(), and save/restore. Its Think() only runs
     physics and clears TH_UPDATEVISUALS (it never calls Present/PresentModelDefChange).
     Terms: sound shader = idSoundShader sound definition from .sndshd; emitter =
     idSoundEmitter created by the sound world; refSound = entity's reference
     sound parameters (shader, origin, volume, waitfortrigger...); spawnargs = map
     entity key/value settings; trigger = activation event.

[RU] Обзор файла (Sound.h): объявляет idSound — универсальную сущность-«динамик»
     на карте. Наследует звуковой интерфейс idEntity (refSound, разбираемый из
     spawnargs) и добавляет поведение динамика: необязательное периодическое
     воспроизведение (wait/random), переключение по триггеру (EV_Activate),
     скриптовые события ON/OFF/TIMER, SetSound() и сохранение/загрузку. Его
     Think() только выполняет физику и сбрасывает TH_UPDATEVISUALS (Present не
     вызывается). Термины: звуковой шейдер — определение звука idSoundShader из
     .sndshd; эмиттер — idSoundEmitter, создаваемый звуковым миром; refSound —
     параметры звука сущности (шейдер, позиция, громкость, waitfortrigger...);
     spawnargs — пары «ключ-значение» сущности на карте; триггер — событие
     активации.

================================================================================
*/
// [EN] (translation of the existing comment) Original note: "Generic sound emitter."
// [RU] (перевод существующего комментария) Исходная заметка: «Универсальный излучатель звука».
/*
===============================================================================

  Generic sound emitter.

===============================================================================
*/

/*
====================
[EN] idSound: generic sound emitter entity (a map speaker). Uses idEntity's
     refSound to play a sound shader at the entity's physics/sound transform,
     optionally re-triggering it on a timer (wait + random delay) or toggling it
     on triggers/events. Lifecycle: spawned by the map/entity system, owned by
     idGameLocal; sound emitter resources are freed through FreeSoundEmitter()
     (handled in idEntity/UpdateChangeableSpawnArgs).
[RU] idSound: сущность-универсальный излучатель звука (динамик на карте).
     Использует refSound из idEntity, чтобы проигрывать звуковой шейдер в позиции
     сущности, при необходимости перезапуская его по таймеру (wait + случайная
     задержка) и переключая по триггерам/событиям. Жизненный цикл: создаётся
     системой карты/сущностей (idGameLocal); ресурсы эмиттера освобождаются через
     FreeSoundEmitter() (в idEntity/UpdateChangeableSpawnArgs).
====================
*/
class idSound : public idEntity {
public:
// [EN] CLASS_PROTOTYPE(idSound): registers idSound in Doom 3's runtime class system so the map can spawn it and scripts can reference it. Macro unchanged.
// [RU] CLASS_PROTOTYPE(idSound): регистрирует idSound в системе классов Doom 3, чтобы карта могла его создать, а скрипты — ссылаться на него. Макрос не изменён.
	CLASS_PROTOTYPE( idSound );

/*
====================
[EN] idSound: constructor (Sound.cpp). Zeroes lastSoundVol and soundVol, clears shakeTranslate and shakeRotate, sets random = 0, wait = 0, timerOn = false and playingUntilTime = 0.
[RU] idSound: конструктор (Sound.cpp). Обнуляет lastSoundVol и soundVol, очищает shakeTranslate и shakeRotate, задаёт random = 0, wait = 0, timerOn = false и playingUntilTime = 0.
====================
*/
					idSound( void );

/*
====================
[EN] Save: writes the sound entity's state to a savegame: lastSoundVol, soundVol, random, wait, timerOn, shakeTranslate, shakeRotate and playingUntilTime.
     @param savefile [EN] savegame writer supplied by the engine.
     @param savefile [RU] объект записи сохранения, переданный движком.
[RU] Save: записывает состояние звуковой сущности в сохранение: lastSoundVol, soundVol, random, wait, timerOn, shakeTranslate, shakeRotate и playingUntilTime.
====================
*/
	void			Save( idSaveGame *savefile ) const;
/*
====================
[EN] Restore: reads the state written by Save() back from a savegame (all eight sound fields).
     @param savefile [EN] savegame reader supplied by the engine.
     @param savefile [RU] объект чтения сохранения, переданный движком.
[RU] Restore: читает обратно из сохранения состояние, записанное Save() (все восемь звуковых полей).
====================
*/
	void			Restore( idRestoreGame *savefile );

/*
====================
[EN] UpdateChangeableSpawnArgs: re-applies spawnargs at runtime/from the editor. Calls idEntity::UpdateChangeableSpawnArgs(), and when source is not NULL: frees the current sound emitter, copies *source into spawnArgs, preserves refSound.referenceSound, re-parses refSound via gameEdit, positions refSound.origin using GetPhysicsToSoundTransform() if available else physics origin, re-reads random and wait (clamping random to wait-0.001 with a warning if random >= wait), then if not waitfortrigger and wait > 0 restarts the periodic timer (timerOn=true, cancels old timer, DoSound(false), posts EV_Speaker_Timer after wait + random*rand), or if not waitfortrigger and not currently playing starts the sound (DoSound(true), timerOn=false).
     @param source [EN] new spawnargs dictionary to apply, or NULL to skip reloading (only the base update runs).
     @param source [RU] словарь новых spawnargs для применения или NULL, чтобы пропустить перезагрузку (выполняется только базовое обновление).
[RU] UpdateChangeableSpawnArgs: заново применяет spawnargs в рантайме/из редактора. Вызывает idEntity::UpdateChangeableSpawnArgs(), и если source не NULL: освобождает текущий звуковой эмиттер, копирует *source в spawnArgs, сохраняет refSound.referenceSound, заново разбирает refSound через gameEdit, ставит refSound.origin через GetPhysicsToSoundTransform() или физический origin, перечитывает random и wait (ограничивая random до wait-0.001 с предупреждением, если random >= wait), затем при !waitfortrigger и wait > 0 перезапускает периодический таймер (timerOn=true, отмена старого таймера, DoSound(false), отложенный EV_Speaker_Timer через wait + random*rand), иначе при !waitfortrigger и если звук ещё не играет — запускает его (DoSound(true), timerOn=false).
====================
*/
	virtual void	UpdateChangeableSpawnArgs( const idDict *source );

/*
====================
[EN] Spawn: initializes the speaker from spawnargs: reads "move" into shakeTranslate and "rotate" into shakeRotate, reads "random" and "wait" (seconds); if wait > 0 and random >= wait clamps random to wait - 0.001 and warns. Resets soundVol and lastSoundVol to 0. If either shake vector is non-zero activates TH_THINK. If not waitfortrigger and wait > 0, sets timerOn = true and posts EV_Speaker_Timer after wait + random*randomFloat seconds; otherwise timerOn = false.
[RU] Spawn: инициализирует динамик по spawnargs: читает "move" в shakeTranslate и "rotate" в shakeRotate, читает "random" и "wait" (секунды); если wait > 0 и random >= wait, ограничивает random до wait - 0.001 и предупреждает. Сбрасывает soundVol и lastSoundVol в 0. Если любой вектор тряски ненулевой — включает TH_THINK. Если !waitfortrigger и wait > 0, ставит timerOn = true и откладывает EV_Speaker_Timer через wait + случайное_число * random секунд; иначе timerOn = false.
====================
*/
	void			Spawn( void );

/*
====================
[EN] ToggleOnOff: declared to toggle the sound on/off using other/activator entities. Original-code note: no implementation of idSound::ToggleOnOff exists in Sound.cpp or elsewhere in this source tree (legacy/unused declaration); do not call it expecting behavior.
     @param other [EN] secondary entity involved in the toggle (intended by signature).
     @param other [RU] вторая сущность, участвующая в переключении (по сигнатуре).
     @param activator [EN] entity that activated the toggle (intended by signature).
     @param activator [RU] сущность, активировавшая переключение (по сигнатуре).
[RU] ToggleOnOff: объявлен для переключения звука вкл/выкл с сущностями other/activator. Замечание об оригинале: реализации idSound::ToggleOnOff нет ни в Sound.cpp, ни где-либо ещё в этом дереве исходников (устаревшее/неиспользуемое объявление); не вызывайте его в расчёте на работу.
====================
*/
	void			ToggleOnOff( idEntity *other, idEntity *activator );
/*
====================
[EN] Think: per-frame update. Calls RunPhysics() and clears TH_UPDATEVISUALS; there is no visual presentation (the original comment in Sound.cpp notes "we never call Present"). Does not process any sound fields itself.
[RU] Think: обновление каждый кадр. Вызывает RunPhysics() и сбрасывает TH_UPDATEVISUALS; визуальной презентации нет (комментарий в Sound.cpp: «we never call Present»). Самостоятельно никакие звуковые поля не обрабатывает.
====================
*/
	void			Think( void );
/*
====================
[EN] SetSound: switches the emitter to another sound shader by name. Looks the shader up with declManager->FindSound(); if it differs from refSound.shader frees the old sound emitter, re-parses refSound from spawnArgs and assigns the new shader. If not waitfortrigger and the sound is not currently playing, starts it via DoSound(true). Original-code quirk: the channel parameter is not used by the implementation (sound always starts on SND_CHANNEL_ANY through DoSound).
     @param sound [EN] name of the sound shader to assign (looked up in declManager).
     @param sound [RU] имя звукового шейдера для назначения (ищется в declManager).
     @param channel [EN] sound channel; declared with default SND_CHANNEL_ANY but ignored by the implementation.
     @param channel [RU] звуковой канал; объявлен со значением по умолчанию SND_CHANNEL_ANY, но реализацией игнорируется.
[RU] SetSound: переключает эмиттер на другой звуковой шейдер по имени. Находит шейдер через declManager->FindSound(); если он отличается от refSound.shader, освобождает старый эмиттер, заново разбирает refSound из spawnArgs и назначает шейдер. Если !waitfortrigger и звук сейчас не играет, запускает его через DoSound(true). Особенность оригинала: параметр channel в реализации не используется (звук всегда запускается на SND_CHANNEL_ANY через DoSound).
====================
*/
	void			SetSound( const char *sound, int channel = SND_CHANNEL_ANY );

/*
====================
[EN] ShowEditingDialog: opens the sound editor tool for this entity via common->InitTool(EDITOR_SOUND, &spawnArgs), letting mappers edit its sound spawnargs.
[RU] ShowEditingDialog: открывает редактор звука для сущности через common->InitTool(EDITOR_SOUND, &spawnArgs), позволяя редактировать звуковые spawnargs.
====================
*/
	virtual void	ShowEditingDialog( void );

private:
// [EN] lastSoundVol: legacy volume field (saved/restored and zeroed in constructor/Spawn); not updated anywhere else in Sound.cpp.
// [RU] lastSoundVol: устаревшее поле громкости (сохраняется/загружается и обнуляется в конструкторе/Spawn); больше нигде в Sound.cpp не обновляется.
	float			lastSoundVol;
// [EN] soundVol: legacy volume field (saved/restored, reset to 0 by constructor and Spawn); not updated anywhere else in Sound.cpp.
// [RU] soundVol: устаревшее поле громкости (сохраняется/загружается, сбрасывается в 0 конструктором и Spawn); больше нигде в Sound.cpp не обновляется.
	float			soundVol;
// [EN] random: spawnarg "random" in seconds. Extra random jitter added to the periodic timer interval: interval = wait + RandomFloat()*random. Must be < wait when wait > 0 (otherwise clamped with a warning). Saved/restored.
// [RU] random: spawnarg "random" в секундах. Добавочный случайный разброс к периоду таймера: интервал = wait + RandomFloat()*random. При wait > 0 должен быть < wait (иначе ограничивается с предупреждением). Сохраняется/загружается.
	float			random;
// [EN] wait: spawnarg "wait" in seconds. When > 0 the speaker plays periodically: the first timer is posted in Spawn() unless waitfortrigger, and each event re-arms EV_Speaker_Timer with wait + random delay. When 0, triggers simply toggle play/stop. Saved/restored.
// [RU] wait: spawnarg "wait" в секундах. При > 0 динамик играет периодически: первый таймер ставится в Spawn() (если не waitfortrigger), и каждое событие перезапускает EV_Speaker_Timer через wait + случайную задержку. При 0 триггеры просто переключают воспроизведение/остановку. Сохраняется/загружается.
	float			wait;
// [EN] timerOn: true while the periodic EV_Speaker_Timer is scheduled/active (wait > 0 mode). Toggled by Spawn(), Event_Trigger(), Event_On(), Event_Off() and UpdateChangeableSpawnArgs(); when cleared, the pending timer event is cancelled. Saved/restored.
// [RU] timerOn: true, пока запланирован/активен периодический EV_Speaker_Timer (режим wait > 0). Меняется в Spawn(), Event_Trigger(), Event_On(), Event_Off() и UpdateChangeableSpawnArgs(); при сбросе отложенное событие таймера отменяется. Сохраняется/загружается.
	bool			timerOn;
// [EN] shakeTranslate: vector from spawnarg "move" (default 0 0 0, units) saved/restored. Original-code quirk: a non-zero value (or shakeRotate) makes Spawn() activate TH_THINK, but Sound.cpp's Think() never applies any shake; likely legacy speaker-shake data.
// [RU] shakeTranslate: вектор из spawnarg "move" (по умолчанию 0 0 0, юниты), сохраняется/загружается. Особенность оригинала: ненулевое значение (как и shakeRotate) включает TH_THINK в Spawn(), но Think() в Sound.cpp никакой тряски не применяет; вероятно, устаревшие данные сотрясения динамика.
	idVec3			shakeTranslate;
// [EN] shakeRotate: angles from spawnarg "rotate" (default 0 0 0, degrees) saved/restored. Original-code quirk: checked in Spawn() to enable TH_THINK, but never applied by Sound.cpp's Think() (legacy field).
// [RU] shakeRotate: углы из spawnarg "rotate" (по умолчанию 0 0 0, градусы), сохраняются/загружаются. Особенность оригинала: проверяется в Spawn() для включения TH_THINK, но никогда не применяется в Think() (устаревшее поле).
	idAngles		shakeRotate;
// [EN] playingUntilTime: gameLocal.time in milliseconds until which the currently started sound will still be playing: DoSound(true) passes it as the duration output to StartSoundShader() (which returns the clip length in ms) and adds gameLocal.time; DoSound(false) resets it to 0. Used in multiplayer Event_Trigger() (gameLocal.time < playingUntilTime) to decide stop-vs-start. Saved/restored.
// [RU] playingUntilTime: gameLocal.time в миллисекундах, до которого ещё будет играть запущенный звук: DoSound(true) передаёт его как выход длительности в StartSoundShader() (возвращает длину клипа в мс) и прибавляет gameLocal.time; DoSound(false) сбрасывает в 0. Используется в мультиплеерном Event_Trigger() (gameLocal.time < playingUntilTime) для выбора «стоп или старт». Сохраняется/загружается.
	int				playingUntilTime;

/*
====================
[EN] Event_Trigger: handler for EV_Activate, toggles the idle sound. If wait > 0: when timerOn is true, sets timerOn = false and cancels EV_Speaker_Timer; otherwise sets timerOn = true, calls DoSound(true) and posts EV_Speaker_Timer after wait + RandomFloat()*random seconds. If wait == 0: in multiplayer stops the sound (DoSound(false)) when it is still playing according to referenceSound and playingUntilTime, otherwise starts it (DoSound(true)); in single-player the same decision uses referenceSound->CurrentlyPlaying().
     @param activator [EN] entity that triggered the speaker (unused here).
     @param activator [RU] сущность, активировавшая динамик (здесь не используется).
[RU] Event_Trigger: обработчик EV_Activate, переключает звук динамика. При wait > 0: если timerOn истинно — ставит timerOn = false и отменяет EV_Speaker_Timer; иначе ставит timerOn = true, вызывает DoSound(true) и откладывает EV_Speaker_Timer через wait + RandomFloat()*random секунд. При wait == 0: в мультиплеере останавливает звук (DoSound(false)), если он ещё играет по referenceSound и playingUntilTime, иначе запускает (DoSound(true)); в одиночной игре то же решение принимается по referenceSound->CurrentlyPlaying().
====================
*/
	void			Event_Trigger( idEntity *activator );
/*
====================
[EN] Event_Timer: periodic timer callback: plays the sound with DoSound(true) and re-posts EV_Speaker_Timer after wait + RandomFloat()*random seconds.
[RU] Event_Timer: обработчик периодического таймера: проигрывает звук через DoSound(true) и заново откладывает EV_Speaker_Timer через wait + RandomFloat()*random секунд.
====================
*/
	void			Event_Timer( void );
/*
====================
[EN] Event_On: script event to turn the speaker on. If wait > 0 sets timerOn = true and posts EV_Speaker_Timer after wait + RandomFloat()*random seconds; always calls DoSound(true).
[RU] Event_On: скриптовое событие включения динамика. При wait > 0 ставит timerOn = true и откладывает EV_Speaker_Timer через wait + RandomFloat()*random секунд; всегда вызывает DoSound(true).
====================
*/
	void			Event_On( void );
/*
====================
[EN] Event_Off: script event to turn the speaker off. If timerOn is true, clears it and cancels EV_Speaker_Timer; then calls DoSound(false).
[RU] Event_Off: скриптовое событие выключения динамика. Если timerOn истинно — сбрасывает его и отменяет EV_Speaker_Timer; затем вызывает DoSound(false).
====================
*/
	void			Event_Off( void );
/*
====================
[EN] DoSound: low-level play/stop helper. play == true: calls StartSoundShader(refSound.shader, SND_CHANNEL_ANY, refSound.parms.soundShaderFlags, true, &playingUntilTime) and adds gameLocal.time to the returned duration so playingUntilTime marks the end time in ms. play == false: stops SND_CHANNEL_ANY via StopSound(..., true) and resets playingUntilTime = 0.
     @param play [EN] true to start the refSound shader, false to stop it.
     @param play [RU] true — запустить шейдер refSound, false — остановить.
[RU] DoSound: низкоуровневый помощник запуска/остановки. play == true: вызывает StartSoundShader(refSound.shader, SND_CHANNEL_ANY, refSound.parms.soundShaderFlags, true, &playingUntilTime) и прибавляет gameLocal.time к полученной длительности, чтобы playingUntilTime содержал время окончания в мс. play == false: останавливает SND_CHANNEL_ANY через StopSound(..., true) и сбрасывает playingUntilTime = 0.
====================
*/
	void			DoSound( bool play );
};

#endif /* !__GAME_SOUND_H__ */
