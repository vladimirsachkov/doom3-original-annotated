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

#ifndef __GAME_LIGHT_H__
#define __GAME_LIGHT_H__

/*
===============================================================================

[EN] File overview (Light.h): declares idLight, the generic light entity used for
     every map light (point, spot, flickering, breakable, etc.). An idLight keeps
     a renderer light description (renderLight), an optional model/flare rendered
     at the same pose, optional looping sound, a stepwise brightness level
     (levels/currentLevel), fades, and optional breakable behavior. See Light.cpp
     for the implementation in the engine source tree.
     Terms: renderLight_t = structure the renderer uses to draw a light;
     shaderparms = generic float parameters passed to materials/shaders;
     lightDef = light definition registered in the renderer world;
     snapshot = compact network state sent to clients; spawnargs = map entity
     key/value settings.

[RU] Обзор файла (Light.h): объявляет idLight — универсальную сущность-свет для
     всех источников света на карте (точечных, прожекторов, мерцающих,
     разрушаемых и т.д.). idLight хранит описание света для рендерера
     (renderLight), необязательную модель/блик на том же положении,
     необязательный зацикленный звук, ступенчатую яркость (levels/currentLevel),
     плавные затухания и разрушаемость. Реализация — в Light.cpp.
     Термины: renderLight_t — структура, по которой рендерер рисует свет;
     shaderparms — универсальные числовые параметры для материалов/шейдеров;
     lightDef — описание света, зарегистрированное в мире рендерера;
     снапшот (snapshot) — компактное сетевое состояние для клиентов;
     spawnargs — пары «ключ-значение» сущности на карте.

===============================================================================
*/
// [EN] (translation of the existing comment) Original note: "Generic light."
// [RU] (перевод существующего комментария) Исходная заметка: «Универсальный источник света».
/*
===============================================================================

  Generic light.

===============================================================================
*/

// [EN] EV_Light_GetLightParm: event definition used to expose reading one renderLight shader parameter (by index) to scripts/other code; defined in Light.cpp.
// [RU] EV_Light_GetLightParm: определение события для чтения одного параметра shaderParms света (по индексу) из скриптов/другого кода; определено в Light.cpp.
extern const idEventDef EV_Light_GetLightParm;
// [EN] EV_Light_SetLightParm: event definition for setting one renderLight shader parameter by index; defined in Light.cpp.
// [RU] EV_Light_SetLightParm: определение события для установки одного параметра shaderParms света по индексу; определено в Light.cpp.
extern const idEventDef EV_Light_SetLightParm;
// [EN] EV_Light_SetLightParms: event definition for setting the four main color/alpha shader parameters at once; defined in Light.cpp.
// [RU] EV_Light_SetLightParms: определение события для одновременной установки четырёх основных параметров цвета/альфы; определено в Light.cpp.
extern const idEventDef EV_Light_SetLightParms;

/*
====================
[EN] idLight: generic light entity. It owns a renderLight_t description presented
     to the renderer through gameRenderWorld (AddLightDef/UpdateLightDef), plus the
     usual idEntity model/flare/skin, physics pose and optional looping sound.
     Brightness is quantized: intensity = currentLevel / levels, multiplied by
     baseColor. Supports On/Off, timed fades, trigger counting and breaking into a
     brokenModel. Lifecycle: spawned by the map/entity system, owned by
     idGameLocal, referenced as idEntity; renderer resources are freed in FreeLightDef
     and the destructor.
[RU] idLight: универсальная сущность-свет. Владеет описанием renderLight_t,
     передаваемым рендереру через gameRenderWorld (AddLightDef/UpdateLightDef), а
     также обычными для idEntity моделью/бликом/скином, физическим положением и
     необязательным зацикленным звуком. Яркость ступенчатая: intensity =
     currentLevel / levels, умножается на baseColor. Поддерживает On/Off,
     затухания по времени, счётчик триггеров и разрушение в brokenModel.
     Владение: создаётся системой карты/сущностей (idGameLocal); ресурсы рендерера
     освобождаются в FreeLightDef и деструкторе.
====================
*/
class idLight : public idEntity {
public:
// [EN] CLASS_PROTOTYPE(idLight): registers idLight in Doom 3's runtime class system so it can be spawned and referenced by class name. Macro unchanged.
// [RU] CLASS_PROTOTYPE(idLight): регистрирует idLight в системе классов Doom 3, чтобы его можно было спавнить и находить по имени класса. Макрос не изменён.
	CLASS_PROTOTYPE( idLight );

/*
====================
[EN] idLight: constructor (Light.cpp). Zeroes renderLight, clears localLightOrigin/axis (axis identity), sets lightDefHandle=-1, levels/currentLevel=0, baseColor=0, breakOnTrigger=false, count/triggercount=0, lightParent=NULL, fadeFrom/fadeTo=(1,1,1,1), fadeStart/fadeEnd=0, soundWasPlaying=false.
[RU] idLight: конструктор (Light.cpp). Обнуляет renderLight, сбрасывает localLightOrigin/axis (ось единичная), задаёт lightDefHandle=-1, levels/currentLevel=0, baseColor=0, breakOnTrigger=false, count/triggercount=0, lightParent=NULL, fadeFrom/fadeTo=(1,1,1,1), fadeStart/fadeEnd=0, soundWasPlaying=false.
====================
*/
					idLight();
/*
====================
[EN] ~idLight: destructor. If the light definition is still registered in the renderer (lightDefHandle != -1), frees it via gameRenderWorld->FreeLightDef(lightDefHandle).
[RU] ~idLight: деструктор. Если описание света ещё зарегистрировано в рендерере (lightDefHandle != -1), освобождает его через gameRenderWorld->FreeLightDef(lightDefHandle).
====================
*/
					~idLight();

/*
====================
[EN] Spawn: initializes the light from spawnargs. Parses renderLight (via gameEdit), computes localLightOrigin/localLightAxis relative to physics, takes baseColor from shaderParms, reads levels (default 1, must be >0, sets currentLevel=levels), prelight model name, start_off, health, broken model name, break, count, resets fade values; if health is set enables damage and prepares the broken model/clip model; posts EV_PostSpawn and calls UpdateVisuals().
[RU] Spawn: инициализирует свет по spawnargs. Разбирает renderLight (через gameEdit), вычисляет localLightOrigin/localLightAxis относительно физики, берёт baseColor из shaderParms, читает levels (по умолчанию 1, должно быть >0, currentLevel=levels), имя prelight-модели, start_off, health, имя broken-модели, break, count, сбрасывает параметры затухания; при заданном health включает урон и готовит broken-модель/клип-модель; отправляет EV_PostSpawn и вызывает UpdateVisuals().
====================
*/
	void			Spawn( void );

/*
====================
[EN] Save: writes the light state to a savegame: renderLight (WriteRenderLight) plus a flag whether prelightModel existed, localLightOrigin, localLightAxis, brokenModel, levels, currentLevel, baseColor, breakOnTrigger, count, triggercount, lightParent reference, fadeFrom, fadeTo, fadeStart, fadeEnd and soundWasPlaying.
     @param savefile [EN] savegame writer supplied by the engine.
     @param savefile [RU] объект записи сохранения, переданный движком.
[RU] Save: записывает состояние света в сохранение: renderLight (WriteRenderLight) и флаг наличия prelightModel, localLightOrigin, localLightAxis, brokenModel, levels, currentLevel, baseColor, breakOnTrigger, count, triggercount, ссылку lightParent, fadeFrom, fadeTo, fadeStart, fadeEnd и soundWasPlaying.
====================
*/
	void			Save( idSaveGame *savefile ) const;					// archives object for save game file
/*
====================
[EN] Restore: reads the state written by Save(). Re-resolves renderLight.prelightModel by name "_prelight_<entity name>" (warns/errors if it was saved as present but is missing), restores the sound emitter via UpdateChangeableSpawnArgs and rebuilds brightness with SetLightLevel().
     @param savefile [EN] savegame reader supplied by the engine.
     @param savefile [RU] объект чтения сохранения, переданный движком.
[RU] Restore: читает состояние, записанное Save(). Заново находит renderLight.prelightModel по имени "_prelight_<имя сущности>" (предупреждает/ошибается, если модель была сохранена, но отсутствует), восстанавливает звук через UpdateChangeableSpawnArgs и пересчитывает яркость через SetLightLevel().
====================
*/
	void			Restore( idRestoreGame *savefile );					// unarchives object from save game file

/*
====================
[EN] UpdateChangeableSpawnArgs: editor/runtime hook that allows changing the light's spawnargs. Calls the idEntity version, frees the old sound emitter, re-parses refSound and renderLight from source (or spawnArgs when source is NULL), starts the sound shader unless waitfortrigger, and updates visuals.
     @param source [EN] dictionary of new spawnargs to apply, or NULL to re-parse this entity's own spawnArgs.
     @param source [RU] словарь новых spawnargs для применения или NULL, чтобы заново разобрать собственные spawnArgs сущности.
[RU] UpdateChangeableSpawnArgs: хук редактора/рантайма для смены spawnargs света. Вызывает версию idEntity, освобождает старый звуковой эмиттер, заново разбирает refSound и renderLight из source (или spawnArgs при source == NULL), запускает звуковой шейдер если не waitfortrigger, и обновляет визуал.
====================
*/
	virtual void	UpdateChangeableSpawnArgs( const idDict *source );
/*
====================
[EN] Think: per-frame update. While TH_THINK is active and a fade is in progress (fadeEnd > 0), interpolates a color between fadeFrom and fadeTo over [fadeStart, fadeEnd] milliseconds, applies it with SetColor(), and when the fade finishes sets color=fadeTo, clears fadeEnd and stops TH_THINK. Always runs physics and calls Present().
[RU] Think: обновление каждый кадр. Пока активен TH_THINK и идёт затухание (fadeEnd > 0), интерполирует цвет между fadeFrom и fadeTo на отрезке [fadeStart, fadeEnd] миллисекунд, применяет его через SetColor(), а по завершении ставит color=fadeTo, сбрасывает fadeEnd и снимает TH_THINK. Всегда выполняет физику и вызывает Present().
====================
*/
	virtual void	Think( void );
/*
====================
[EN] FreeLightDef: removes the light definition from the renderer (gameRenderWorld->FreeLightDef) if one is registered and resets lightDefHandle to -1. Safe to call repeatedly; the light is re-added on the next PresentLightDefChange().
[RU] FreeLightDef: удаляет описание света из рендерера (gameRenderWorld->FreeLightDef), если оно зарегистрировано, и сбрасывает lightDefHandle в -1. Можно вызывать повторно; при следующем PresentLightDefChange() свет будет добавлен заново.
====================
*/
	virtual void	FreeLightDef( void );
/*
====================
[EN] GetPhysicsToSoundTransform: overrides idEntity's hook that tells the sound system where the entity's sound emitter is relative to its physics pose. For a light the sound source sits at localLightOrigin + renderLight.lightCenter and rotates with localLightAxis * physics axis.
     @param origin [EN] output: sound origin offset in physics-local space (world units).
     @param origin [RU] выход: смещение источника звука в локальном пространстве физики (мировые юниты).
     @param axis [EN] output: sound orientation relative to the physics axis (3x3 rotation).
     @param axis [RU] выход: ориентация звука относительно оси физики (матрица поворота 3x3).
     @return [EN] always true, meaning the light provides a custom sound transform.
     @return [RU] всегда true — свет задаёт собственную трансформацию для звука.
[RU] GetPhysicsToSoundTransform: переопределяет хук idEntity, сообщающий звуковой системе положение звукового эмиттера относительно физического положения. Для света источник звука находится в localLightOrigin + renderLight.lightCenter и поворачивается вместе с localLightAxis * ось физики.
====================
*/
	virtual bool	GetPhysicsToSoundTransform( idVec3 &origin, idMat3 &axis );
/*
====================
[EN] Present: sends the light and its optional attached model/flare to the renderer. Does nothing unless TH_UPDATEVISUALS is set. Calls idEntity::Present(), derives renderLight.origin/axis from the physics pose and localLight pose, binds referenceSound (to lightParent's emitter when set, otherwise to this entity's refSound emitter), then updates the light def and model def in the renderer.
[RU] Present: передаёт свет и необязательную модель/блик рендереру. Ничего не делает без флага TH_UPDATEVISUALS. Вызывает idEntity::Present(), вычисляет renderLight.origin/axis из физического и локального положения, привязывает referenceSound (к эмиттеру lightParent, если задан, иначе к эмиттеру refSound сущности), затем обновляет light def и model def в рендерере.
====================
*/
	void			Present( void );

/*
====================
[EN] SaveState: copies all non-editor spawnargs (skips keys containing "editor_" or "parse_") into the caller's dictionary so the light's configuration can be stored/restored (editor and save-state helper).
     @param args [EN] output dictionary that receives a copy of the entity's spawnargs.
     @param args [RU] выходной словарь, куда копируются spawnargs сущности.
[RU] SaveState: копирует все spawnargs, кроме редакторских (пропускает ключи, содержащие "editor_" или "parse_"), в переданный словарь, чтобы конфигурацию света можно было сохранить/восстановить (помощник редактора и сохранения состояния).
====================
*/
	void			SaveState( idDict *args );
/*
====================
[EN] SetColor (RGB overload): sets the light's base RGB color (0..1 floats) and recalculates the current light level, which pushes the new color to the renderer.
     @param red [EN] base red component (0..1).
     @param red [RU] базовая красная составляющая (0..1).
     @param green [EN] base green component (0..1).
     @param green [RU] базовая зелёная составляющая (0..1).
     @param blue [EN] base blue component (0..1).
     @param blue [RU] базовая синяя составляющая (0..1).
[RU] SetColor (перегрузка RGB): задаёт базовый RGB-цвет света (доли 0..1) и пересчитывает текущий уровень яркости, отправляя новый цвет в рендерер.
====================
*/
	virtual void	SetColor( float red, float green, float blue );
/*
====================
[EN] SetColor (RGBA overload): sets baseColor from the vector's RGB part, stores its alpha in renderLight/renderEntity shaderParms and recalculates the light level.
     @param color [EN] RGBA color vector; RGB becomes baseColor, A becomes SHADERPARM_ALPHA.
     @param color [RU] вектор цвета RGBA: RGB становится baseColor, A — SHADERPARM_ALPHA.
[RU] SetColor (перегрузка RGBA): задаёт baseColor из RGB-части вектора, записывает альфу в shaderParms света и модели и пересчитывает уровень яркости.
====================
*/
	virtual void	SetColor( const idVec4 &color );
/*
====================
[EN] GetColor (idVec3 overload): reads the light's current RGB color (already scaled by the current level) from renderLight shaderParms into out.
     @param out [EN] output: current red, green and blue values.
     @param out [RU] выход: текущие значения красного, зелёного и синего.
[RU] GetColor (перегрузка idVec3): читает текущий RGB-цвет света (уже умноженный на текущий уровень) из shaderParms света в out.
====================
*/
	virtual void	GetColor( idVec3 &out ) const;
/*
====================
[EN] GetColor (idVec4 overload): reads the light's current RGBA values (RGB scaled by level, alpha from shaderParms) into out.
     @param out [EN] output: current red, green, blue and alpha values.
     @param out [RU] выход: текущие значения красного, зелёного, синего и альфы.
[RU] GetColor (перегрузка idVec4): читает текущие значения RGBA света (RGB с учётом уровня, альфа из shaderParms) в out.
====================
*/
	virtual void	GetColor( idVec4 &out ) const;
/*
====================
[EN] GetBaseColor: inline accessor returning a const reference to baseColor, the unscaled RGB color the light was configured with (before brightness levels are applied).
     @return [EN] const reference to baseColor (RGB, unscaled); valid while the light exists.
     @return [RU] const-ссылка на baseColor (RGB без масштабирования); действительна, пока существует свет.
[RU] GetBaseColor: встроенный метод, возвращающий const-ссылку на baseColor — базовый RGB-цвет света без учёта ступеней яркости.
====================
*/
	const idVec3 &	GetBaseColor( void ) const { return baseColor; }
/*
====================
[EN] SetShader: changes the light's shader/material (texture that shapes the light) to the material named shadername. NULL is allowed; the renderer light def is updated immediately.
     @param shadername [EN] name of the material to use as the light shader, or NULL to clear it (missing material is allowed here).
     @param shadername [RU] имя материала-шейдера света или NULL, чтобы очистить (отсутствие материала здесь допускается).
[RU] SetShader: меняет шейдер/материал света (текстуру, задающую форму света) на материал с именем shadername. NULL допустим; описание света в рендерере обновляется сразу.
====================
*/
	void			SetShader( const char *shadername );
/*
====================
[EN] SetLightParm: sets one generic renderLight shader parameter by index (0..MAX_ENTITY_SHADER_PARMS-1). Out-of-range indices raise gameLocal.Error(); the renderer light def is updated immediately.
     @param parmnum [EN] shader parameter index (0..MAX_ENTITY_SHADER_PARMS-1).
     @param parmnum [RU] индекс параметра шейдера (0..MAX_ENTITY_SHADER_PARMS-1).
     @param value [EN] float value to store in renderLight.shaderParms[parmnum].
     @param value [RU] значение float для записи в renderLight.shaderParms[parmnum].
[RU] SetLightParm: задаёт один универсальный параметр shaderParms света по индексу (0..MAX_ENTITY_SHADER_PARMS-1). Недопустимый индекс вызывает gameLocal.Error(); описание света в рендерере обновляется сразу.
====================
*/
	void			SetLightParm( int parmnum, float value );
/*
====================
[EN] SetLightParms: sets the four basic shader parameters (red, green, blue, alpha) on both renderLight and renderEntity and updates both in the renderer.
     @param parm0 [EN] red component (SHADERPARM_RED).
     @param parm0 [RU] красная составляющая (SHADERPARM_RED).
     @param parm1 [EN] green component (SHADERPARM_GREEN).
     @param parm1 [RU] зелёная составляющая (SHADERPARM_GREEN).
     @param parm2 [EN] blue component (SHADERPARM_BLUE).
     @param parm2 [RU] синяя составляющая (SHADERPARM_BLUE).
     @param parm3 [EN] alpha component (SHADERPARM_ALPHA).
     @param parm3 [RU] альфа-составляющая (SHADERPARM_ALPHA).
[RU] SetLightParms: задаёт четыре базовых параметра шейдера (красный, зелёный, синий, альфа) одновременно для renderLight и renderEntity и обновляет оба в рендерере.
====================
*/
	void			SetLightParms( float parm0, float parm1, float parm2, float parm3 );
/*
====================
[EN] SetRadiusXYZ: sets the light's reach along its three local axes separately (elliptical light volume, world units) in renderLight.lightRadius and updates the renderer light def.
     @param x [EN] light radius along local X in world units.
     @param x [RU] радиус света по локальной оси X в мировых юнитах.
     @param y [EN] light radius along local Y in world units.
     @param y [RU] радиус света по локальной оси Y в мировых юнитах.
     @param z [EN] light radius along local Z in world units.
     @param z [RU] радиус света по локальной оси Z в мировых юнитах.
[RU] SetRadiusXYZ: задаёт дальность света по трём локальным осям отдельно (эллиптический объём света, мировые юниты) в renderLight.lightRadius и обновляет описание света в рендерере.
====================
*/
	void			SetRadiusXYZ( float x, float y, float z );
/*
====================
[EN] SetRadius: sets an equal light radius on all three local axes (renderLight.lightRadius[0..2]) and updates the renderer light def.
     @param radius [EN] light radius in world units on all axes.
     @param radius [RU] радиус света по всем осям в мировых юнитах.
[RU] SetRadius: задаёт одинаковый радиус света по всем трём локальным осям (renderLight.lightRadius[0..2]) и обновляет описание света в рендерере.
====================
*/
	void			SetRadius( float radius );
/*
====================
[EN] On: turns the light on to full level (currentLevel = levels). Offsets SHADERPARM_TIMEOFFSET by -game time so the light shader is in sync after being off, restarts the looping sound if it was playing before Off() (or waitfortrigger is set) and a shader exists, applies the level and queues visual update.
[RU] On: включает свет на полный уровень (currentLevel = levels). Сдвигает SHADERPARM_TIMEOFFSET на -игровое время, чтобы шейдер света синхронизировался после выключения, перезапускает зацикленный звук, если он играл до Off() (или задан waitfortrigger) и есть шейдер, применяет уровень и запрашивает обновление визуала.
====================
*/
	void			On( void );
/*
====================
[EN] Off: turns the light off (currentLevel = 0). If the looping sound is currently playing, stops it and sets soundWasPlaying=true so On() can resume it; applies the zero level and queues visual update.
[RU] Off: выключает свет (currentLevel = 0). Если зацикленный звук сейчас играет, останавливает его и ставит soundWasPlaying=true, чтобы On() мог возобновить звук; применяет нулевой уровень и запрашивает обновление визуала.
====================
*/
	void			Off( void );
/*
====================
[EN] Fade: starts a timed color fade. Captures the current color via GetColor(fadeFrom), stores target color `to`, sets fadeStart = gameLocal.time and fadeEnd = gameLocal.time + SEC2MS(fadeTime), and activates TH_THINK so Think() interpolates and applies the color each frame.
     @param to [EN] target RGBA color to fade to.
     @param to [RU] целевой цвет RGBA, к которому идёт затухание.
     @param fadeTime [EN] fade duration in seconds.
     @param fadeTime [RU] длительность затухания в секундах.
[RU] Fade: запускает плавное изменение цвета по времени. Запоминает текущий цвет через GetColor(fadeFrom), сохраняет целевой цвет `to`, задаёт fadeStart = gameLocal.time и fadeEnd = gameLocal.time + SEC2MS(fadeTime), и включает TH_THINK, чтобы Think() каждый кадр интерполировал и применял цвет.
====================
*/
	void			Fade( const idVec4 &to, float fadeTime );
/*
====================
[EN] FadeOut: fades the light to black (colorBlack) over `time` seconds using Fade().
     @param time [EN] fade duration in seconds.
     @param time [RU] длительность затухания в секундах.
[RU] FadeOut: плавно гасит свет в чёрный цвет (colorBlack) за `time` секунд через Fade().
====================
*/
	void			FadeOut( float time );
/*
====================
[EN] FadeIn: sets currentLevel = levels and starts Fade() from the current light color to the configured "_color" spawnarg (default "1 1 1", alpha 1) over `time` seconds.
     @param time [EN] fade duration in seconds.
     @param time [RU] длительность затухания в секундах.
[RU] FadeIn: выставляет currentLevel = levels и запускает Fade() от текущего цвета света к значению spawnarg "_color" (по умолчанию "1 1 1", альфа 1) за `time` секунд.
====================
*/
	void			FadeIn( float time );
/*
====================
[EN] Killed: damage callback invoked when the light's health reaches zero; simply breaks the light via BecomeBroken(attacker).
     @param inflictor [EN] entity that caused the damage (unused here).
     @param inflictor [RU] сущность, нанёсшая урон (здесь не используется).
     @param attacker [EN] entity credited as attacker; passed to BecomeBroken().
     @param attacker [RU] сущность-атакующий; передаётся в BecomeBroken().
     @param damage [EN] amount of damage (unused here).
     @param damage [RU] величина урона (здесь не используется).
     @param dir [EN] direction of the damage (unused here).
     @param dir [RU] направление урона (здесь не используется).
     @param location [EN] hit location id on the model (unused here).
     @param location [RU] идентификатор места попадания на модели (здесь не используется).
[RU] Killed: обработчик урона при обнулении health света; просто ломает свет через BecomeBroken(attacker).
====================
*/
	void			Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );
/*
====================
[EN] BecomeBroken: breaks the light. Disables further damage; if brokenModel is set switches to that model and (unless spawnarg nonsolid) installs its clip model with CONTENTS_SOLID; otherwise if "hideModelOnBreak" is set hides the model and clears contents. On the server it sends EVENT_BECOMEBROKEN to clients and, if "def_damage" is set, applies radius damage at the model center. On clients it is also called from ClientReceiveEvent.
     @param activator [EN] entity to credit for breaking the light (used for damage/kills; may be NULL on clients).
     @param activator [RU] сущность, которой засчитывается разрушение света (для урона/убийств; на клиентах может быть NULL).
[RU] BecomeBroken: ломает свет. Отключает дальнейший урон; если задана brokenModel, переключает модель и (если нет spawnarg nonsolid) ставит её клип-модель с CONTENTS_SOLID; иначе при "hideModelOnBreak" скрывает модель и очищает contents. На сервере рассылает клиентам EVENT_BECOMEBROKEN и при "def_damage" наносит радиальный урон в центре модели. На клиентах также вызывается из ClientReceiveEvent.
====================
*/
	void			BecomeBroken( idEntity *activator );
/*
====================
[EN] GetLightDefHandle: inline accessor returning the renderer handle of this light's registered light definition, or -1 if the light has not been presented to the renderer yet.
     @return [EN] qhandle_t lightDefHandle (-1 when not registered).
     @return [RU] qhandle_t lightDefHandle (-1, если не зарегистрировано).
[RU] GetLightDefHandle: встроенный метод, возвращающий дескриптор зарегистрированного в рендерере описания света или -1, если свет ещё не был передан рендереру.
====================
*/
	qhandle_t		GetLightDefHandle( void ) const { return lightDefHandle; }
/*
====================
[EN] SetLightParent: inline setter for lightParent, the optional entity whose sound emitter this light shares so light shader effects stay synchronized with that entity's sound; NULL clears the parent.
     @param lparent [EN] parent entity providing the shared sound emitter, or NULL.
     @param lparent [RU] родительская сущность, дающая общий звуковой эмиттер, или NULL.
[RU] SetLightParent: встроенный сеттер lightParent — необязательной сущности, чей звуковой эмиттер использует свет для синхронизации шейдерных эффектов со звуком; NULL очищает родителя.
====================
*/
	void			SetLightParent( idEntity *lparent ) { lightParent = lparent; }
/*
====================
[EN] SetLightLevel: recomputes the visible light color. intensity = currentLevel / levels; color = baseColor * intensity. Writes that color into renderLight and renderEntity shaderParms (RED/GREEN/BLUE) and pushes both changes to the renderer.
[RU] SetLightLevel: пересчитывает видимый цвет света. intensity = currentLevel / levels; color = baseColor * intensity. Записывает цвет в shaderParms (RED/GREEN/BLUE) для renderLight и renderEntity и отправляет оба изменения в рендерер.
====================
*/
	void			SetLightLevel( void );

/*
====================
[EN] ShowEditingDialog: opens the appropriate editor dialog for this entity. When g_editEntityMode == 1 invokes the light editor (EDITOR_LIGHT), otherwise the sound editor (EDITOR_SOUND), passing the entity's spawnargs.
[RU] ShowEditingDialog: открывает подходящий редактор для сущности. При g_editEntityMode == 1 вызывается редактор света (EDITOR_LIGHT), иначе редактор звука (EDITOR_SOUND); передаются spawnargs сущности.
====================
*/
	virtual void	ShowEditingDialog( void );

// [EN] Anonymous enum extending idEntity's event ids with light-specific network event numbers.
// [RU] Анонимный enum, расширяющий идентификаторы событий idEntity номерами сетевых событий света.
	enum {
// [EN] EVENT_BECOMEBROKEN: first event id after the base idEntity events (idEntity::EVENT_MAXEVENTS); sent from server to clients when the light breaks so clients call BecomeBroken(NULL).
// [RU] EVENT_BECOMEBROKEN: первый идентификатор события после событий базового idEntity (idEntity::EVENT_MAXEVENTS); отправляется с сервера клиентам при разрушении света, чтобы клиенты вызвали BecomeBroken(NULL).
		EVENT_BECOMEBROKEN = idEntity::EVENT_MAXEVENTS,
// [EN] EVENT_MAXEVENTS: sentinel equal to the next free event id after EVENT_BECOMEBROKEN, following idEntity's EVENT_MAXEVENTS convention.
// [RU] EVENT_MAXEVENTS: маркер, равный следующему свободному идентификатору после EVENT_BECOMEBROKEN, по соглашению idEntity::EVENT_MAXEVENTS.
		EVENT_MAXEVENTS
	};

/*
====================
[EN] ClientPredictionThink: client-side prediction update; simply calls Think() so predicted light state (levels, fade) stays consistent on the client.
[RU] ClientPredictionThink: обновление клиентского предсказания; просто вызывает Think(), чтобы предсказанное состояние света (уровни, затухание) оставалось согласованным на клиенте.
====================
*/
	virtual void	ClientPredictionThink( void );
/*
====================
[EN] WriteToSnapshot: packs the network-relevant light state for delta snapshots: physics pose and binding, currentLevel, packed baseColor, lightRadius (quantized floats), shaderParms RGBA/TIMESCALE/TIMEOFFSET/MODE, and the entity color snapshot. Shader/material pointers and some fade data are noted as not sent (see original FIXME comments).
     @param msg [EN] outgoing bit-message delta to write the state into.
     @param msg [RU] исходящая дельта-битовая посылка, в которую пишется состояние.
[RU] WriteToSnapshot: упаковывает сетевое состояние света для дельта-снапшотов: физическое положение и привязку, currentLevel, упакованный baseColor, lightRadius (квантованные float), shaderParms RGBA/TIMESCALE/TIMEOFFSET/MODE и цветовой снапшот сущности. Указатели шейдера и часть данных затухания не передаются (см. исходные FIXME).
====================
*/
	virtual void	WriteToSnapshot( idBitMsgDelta &msg ) const;
/*
====================
[EN] ReadFromSnapshot: reads a snapshot written by WriteToSnapshot. If currentLevel changed, calls On()/Off() to keep light sound in sync (noted in code: this may be slightly out of sync between clients but avoids global events); updates baseColor, lightRadius, shaderParms, and if anything changed either recomputes level (SetLightLevel) or just refreshes renderer definitions.
     @param msg [EN] incoming bit-message delta to read the state from.
     @param msg [RU] входящая дельта-битовая посылка для чтения состояния.
[RU] ReadFromSnapshot: читает снапшот, записанный WriteToSnapshot. При изменении currentLevel вызывает On()/Off(), чтобы синхронизировать звук света (в коде отмечено: у клиентов возможна небольшая рассинхронизация, зато нет глобальных событий); обновляет baseColor, lightRadius, shaderParms и при изменениях либо пересчитывает уровень (SetLightLevel), либо просто обновляет описания в рендерере.
====================
*/
	virtual void	ReadFromSnapshot( const idBitMsgDelta &msg );
/*
====================
[EN] ClientReceiveEvent: handles events sent from server to clients for this light. EVENT_BECOMEBROKEN calls BecomeBroken(NULL); any other event is forwarded to idEntity::ClientReceiveEvent().
     @param event [EN] event identifier (e.g. EVENT_BECOMEBROKEN).
     @param event [RU] идентификатор события (например, EVENT_BECOMEBROKEN).
     @param time [EN] game time in milliseconds when the event was generated.
     @param time [RU] игровое время в миллисекундах, когда событие было создано.
     @param msg [EN] message payload containing event arguments.
     @param msg [RU] полезная нагрузка сообщения с аргументами события.
     @return [EN] true if the event was handled by this class or a base class; false otherwise.
     @return [RU] true, если событие обработано этим или базовым классом; иначе false.
[RU] ClientReceiveEvent: обрабатывает события, отправленные сервером клиентам для этого света. EVENT_BECOMEBROKEN вызывает BecomeBroken(NULL); любое другое событие передаётся в idEntity::ClientReceiveEvent().
====================
*/
	virtual bool	ClientReceiveEvent( int event, int time, const idBitMsg &msg );

private:
// [EN] renderLight: renderLight_t description of the light sent to the renderer (origin, axis, lightCenter, lightRadius, shader/material, shaderParms, noShadows, noSpecular, parallel, prelightModel, referenceSound). Parsed from spawnargs in Spawn() and serialized with WriteRenderLight.
// [RU] renderLight: описание света renderLight_t для рендерера (origin, axis, lightCenter, lightRadius, shader/материал, shaderParms, noShadows, noSpecular, parallel, prelightModel, referenceSound). Разбирается из spawnargs в Spawn() и сериализуется через WriteRenderLight.
	renderLight_t	renderLight;				// light presented to the renderer
// [EN] localLightOrigin: light origin relative to the entity's physics origin, in physics-local space (world units). Used by Present() to compute renderLight.origin = physicsOrigin + physicsAxis * localLightOrigin, and by GetPhysicsToSoundTransform().
// [RU] localLightOrigin: положение света относительно физического origin сущности в локальном пространстве физики (мировые юниты). Используется в Present() для renderLight.origin = physicsOrigin + physicsAxis * localLightOrigin и в GetPhysicsToSoundTransform().
	idVec3			localLightOrigin;			// light origin relative to the physics origin
// [EN] localLightAxis: light rotation relative to the entity's physics axis (3x3 matrix). Used by Present() to compute renderLight.axis = localLightAxis * physicsAxis, and for the sound transform.
// [RU] localLightAxis: поворот света относительно оси физики сущности (матрица 3x3). Используется в Present() для renderLight.axis = localLightAxis * physicsAxis и для трансформации звука.
	idMat3			localLightAxis;				// light axis relative to physics axis
// [EN] lightDefHandle: renderer handle (qhandle_t) of the light definition registered via gameRenderWorld->AddLightDef; -1 when the light is not currently registered. Freed in FreeLightDef()/destructor.
// [RU] lightDefHandle: дескриптор (qhandle_t) описания света, зарегистрированного через gameRenderWorld->AddLightDef; -1, когда свет не зарегистрирован. Освобождается в FreeLightDef()/деструкторе.
	qhandle_t		lightDefHandle;				// handle to renderer light def
// [EN] brokenModel: name of the model displayed after the light is broken (spawnarg "broken", or derived from the visual model name by inserting "_broken" before the extension when health is set). Empty string when no broken model is used.
// [RU] brokenModel: имя модели, показываемой после разрушения света (spawnarg "broken" или производное от модели: "_broken" перед расширением, если задан health). Пустая строка, если разрушенная модель не используется.
	idStr			brokenModel;
// [EN] levels: total number of brightness levels configured by spawnarg "levels" (default 1; must be > 0). currentLevel/levels gives the light intensity multiplier. Saved/restored and sent via toggle logic.
// [RU] levels: общее число ступеней яркости из spawnarg "levels" (по умолчанию 1; должно быть > 0). currentLevel/levels задаёт множитель яркости. Сохраняется/загружается.
	int				levels;
// [EN] currentLevel: current brightness step in range 0..levels. 0 means off, levels means full brightness; intensity = currentLevel / levels. Changed by On/Off/toggle and synchronized in network snapshots; saved/restored.
// [RU] currentLevel: текущая ступень яркости в диапазоне 0..levels. 0 — выключен, levels — полная яркость; intensity = currentLevel / levels. Меняется в On/Off/переключателе и синхронизируется в сетевых снапшотах; сохраняется/загружается.
	int				currentLevel;
// [EN] baseColor: base RGB color of the light (0..1 per channel), taken from renderLight shaderParms at Spawn or set by SetColor. Actual displayed color is baseColor * (currentLevel / levels); stored in network snapshots.
// [RU] baseColor: базовый RGB-цвет света (0..1 на канал), берётся из shaderParms при Spawn или задаётся SetColor. Отображаемый цвет = baseColor * (currentLevel / levels); передаётся в сетевых снапшотах.
	idVec3			baseColor;
// [EN] breakOnTrigger: spawnarg "break" flag. When true, the next qualifying trigger (after count triggers) breaks the light via BecomeBroken() instead of toggling it, and the flag is cleared.
// [RU] breakOnTrigger: флаг spawnarg "break". Если true, следующий сработавший триггер (после count срабатываний) ломает свет через BecomeBroken() вместо переключения, после чего флаг сбрасывается.
	bool			breakOnTrigger;
// [EN] count: spawnarg "count" (default 1): how many trigger activations are required before the light actually toggles/breaks. Saved/restored.
// [RU] count: spawnarg "count" (по умолчанию 1): сколько активаций триггера нужно, чтобы свет действительно переключился/сломался. Сохраняется/загружается.
	int				count;
// [EN] triggercount: number of trigger activations accumulated so far toward count; reset to 0 each time the light toggles/breaks. Saved/restored.
// [RU] triggercount: сколько активаций триггера уже накоплено к count; сбрасывается в 0 при каждом переключении/разрушении света. Сохраняется/загружается.
	int				triggercount;
// [EN] lightParent: optional pointer to a parent entity whose sound emitter this light uses (renderLight/renderEntity.referenceSound) so shader effects stay in sync with that entity's sound. NULL means the light uses its own refSound emitter. Set by SetLightParent()/Event_SetSoundHandles(); saved/restored.
// [RU] lightParent: необязательный указатель на родительскую сущность, чей звуковой эмиттер использует свет (renderLight/renderEntity.referenceSound), чтобы шейдерные эффекты синхронизировались с её звуком. NULL — свет использует собственный эмиттер refSound. Задаётся SetLightParent()/Event_SetSoundHandles(); сохраняется/загружается.
	idEntity *		lightParent;
// [EN] fadeFrom: RGBA color at the start of the active fade, captured from GetColor() when Fade() begins. Interpolation goes from fadeFrom to fadeTo. Saved/restored (though snapshots currently omit fade data).
// [RU] fadeFrom: RGBA-цвет в начале активного затухания, снимается через GetColor() при запуске Fade(). Интерполяция идёт от fadeFrom к fadeTo. Сохраняется/загружается (в снапшотах данные затухания сейчас не передаются).
	idVec4			fadeFrom;
// [EN] fadeTo: target RGBA color of the active fade (e.g. black in FadeOut, configured color in FadeIn). Saved/restored.
// [RU] fadeTo: целевой RGBA-цвет активного затухания (например, чёрный в FadeOut, заданный цвет в FadeIn). Сохраняется/загружается.
	idVec4			fadeTo;
// [EN] fadeStart: gameLocal.time in milliseconds when the current fade started; used as the left end of the color interpolation. Saved/restored.
// [RU] fadeStart: gameLocal.time в миллисекундах, когда началось текущее затухание; левая граница интерполяции цвета. Сохраняется/загружается.
	int				fadeStart;
// [EN] fadeEnd: gameLocal.time in milliseconds when the current fade ends; 0 means no fade is active. While gameLocal.time < fadeEnd Think() interpolates; at expiry fadeEnd is cleared and TH_THINK is dropped. Saved/restored.
// [RU] fadeEnd: gameLocal.time в миллисекундах, когда текущее затухание закончится; 0 — затухания нет. Пока gameLocal.time < fadeEnd, Think() интерполирует цвет; по истечении fadeEnd сбрасывается и TH_THINK снимается. Сохраняется/загружается.
	int				fadeEnd;
// [EN] soundWasPlaying: remembers that the looping sound was stopped by Off() so that On() can restart it; also set when refSound.waitfortrigger is used. Cleared once the sound is started again. Saved/restored.
// [RU] soundWasPlaying: помнит, что зацикленный звук был остановлен в Off(), чтобы On() мог его перезапустить; также учитывается при refSound.waitfortrigger. Сбрасывается после повторного запуска звука. Сохраняется/загружается.
	bool			soundWasPlaying;

private:
/*
====================
[EN] PresentLightDefChange: pushes renderLight to the renderer: if lightDefHandle == -1 calls gameRenderWorld->AddLightDef(&renderLight) and stores the new handle, otherwise calls UpdateLightDef(lightDefHandle, &renderLight).
[RU] PresentLightDefChange: передаёт renderLight в рендерер: если lightDefHandle == -1, вызывает gameRenderWorld->AddLightDef(&renderLight) и сохраняет новый дескриптор, иначе UpdateLightDef(lightDefHandle, &renderLight).
====================
*/
	void			PresentLightDefChange( void );
/*
====================
[EN] PresentModelDefChange: pushes the entity's optional visual model (renderEntity) to the renderer. Does nothing if there is no hModel or the entity is hidden; otherwise AddEntityDef() the first time (storing modelDefHandle) or UpdateEntityDef() afterwards.
[RU] PresentModelDefChange: передаёт в рендерер необязательную визуальную модель сущности (renderEntity). Ничего не делает без hModel или если сущность скрыта; иначе первый раз вызывает AddEntityDef() (сохраняя modelDefHandle), а затем UpdateEntityDef().
====================
*/
	void			PresentModelDefChange( void );

/*
====================
[EN] Event_SetShader: script event wrapper that calls SetShader(shadername).
     @param shadername [EN] name of the new light material/shader.
     @param shadername [RU] имя нового материала/шейдера света.
[RU] Event_SetShader: обёртка скриптового события, вызывающая SetShader(shadername).
====================
*/
	void			Event_SetShader( const char *shadername );
/*
====================
[EN] Event_GetLightParm: script event that validates parmnum (0..MAX_ENTITY_SHADER_PARMS-1) and returns renderLight.shaderParms[parmnum] to the calling script thread via idThread::ReturnFloat(). Out-of-range raises gameLocal.Error().
     @param parmnum [EN] shader parameter index to read.
     @param parmnum [RU] индекс читаемого параметра шейдера.
[RU] Event_GetLightParm: скриптовое событие, проверяющее parmnum (0..MAX_ENTITY_SHADER_PARMS-1) и возвращающее renderLight.shaderParms[parmnum] в скриптовый поток через idThread::ReturnFloat(). Недопустимый индекс вызывает gameLocal.Error().
====================
*/
	void			Event_GetLightParm( int parmnum );
/*
====================
[EN] Event_SetLightParm: script event wrapper that calls SetLightParm(parmnum, value).
     @param parmnum [EN] shader parameter index to write.
     @param parmnum [RU] индекс записываемого параметра шейдера.
     @param value [EN] new float value for that parameter.
     @param value [RU] новое значение float для этого параметра.
[RU] Event_SetLightParm: обёртка скриптового события, вызывающая SetLightParm(parmnum, value).
====================
*/
	void			Event_SetLightParm( int parmnum, float value );
/*
====================
[EN] Event_SetLightParms: script event wrapper that calls SetLightParms(parm0, parm1, parm2, parm3).
     @param parm0 [EN] red component (0..1).
     @param parm0 [RU] красная составляющая (0..1).
     @param parm1 [EN] green component (0..1).
     @param parm1 [RU] зелёная составляющая (0..1).
     @param parm2 [EN] blue component (0..1).
     @param parm2 [RU] синяя составляющая (0..1).
     @param parm3 [EN] alpha component (0..1).
     @param parm3 [RU] альфа-составляющая (0..1).
[RU] Event_SetLightParms: обёртка скриптового события, вызывающая SetLightParms(parm0, parm1, parm2, parm3).
====================
*/
	void			Event_SetLightParms( float parm0, float parm1, float parm2, float parm3 );
/*
====================
[EN] Event_SetRadiusXYZ: script event wrapper that calls SetRadiusXYZ(x, y, z).
     @param x [EN] light radius along local X (world units).
     @param x [RU] радиус света по локальной X (мировые юниты).
     @param y [EN] light radius along local Y (world units).
     @param y [RU] радиус света по локальной Y (мировые юниты).
     @param z [EN] light radius along local Z (world units).
     @param z [RU] радиус света по локальной Z (мировые юниты).
[RU] Event_SetRadiusXYZ: обёртка скриптового события, вызывающая SetRadiusXYZ(x, y, z).
====================
*/
	void			Event_SetRadiusXYZ( float x, float y, float z );
/*
====================
[EN] Event_SetRadius: script event wrapper that calls SetRadius(radius).
     @param radius [EN] new equal light radius in world units.
     @param radius [RU] новый одинаковый радиус света в мировых юнитах.
[RU] Event_SetRadius: обёртка скриптового события, вызывающая SetRadius(radius).
====================
*/
	void			Event_SetRadius( float radius );
/*
====================
[EN] Event_Hide: script event that hides the entity's visual model (Hide()), refreshes the model in the renderer and turns the light off (Off()).
[RU] Event_Hide: скриптовое событие, скрывающее визуальную модель (Hide()), обновляющее модель в рендерере и выключающее свет (Off()).
====================
*/
	void			Event_Hide( void );
/*
====================
[EN] Event_Show: script event that shows the entity's visual model (Show()), refreshes the model in the renderer and turns the light on (On()).
[RU] Event_Show: скриптовое событие, показывающее визуальную модель (Show()), обновляющее модель в рендерере и включающее свет (On()).
====================
*/
	void			Event_Show( void );
/*
====================
[EN] Event_On: script event wrapper that calls On().
[RU] Event_On: обёртка скриптового события, вызывающая On().
====================
*/
	void			Event_On( void );
/*
====================
[EN] Event_Off: script event wrapper that calls Off().
[RU] Event_Off: обёртка скриптового события, вызывающая Off().
====================
*/
	void			Event_Off( void );
/*
====================
[EN] Event_ToggleOnOff: trigger handler that counts activations. Increments triggercount and returns until it reaches count; then resets triggercount. If breakOnTrigger is set, breaks the light via BecomeBroken(activator) and clears the flag; otherwise toggles brightness: if currentLevel == 0 calls On(), else decrements currentLevel and calls Off() when it hits 0 or SetLightLevel() when intermediate steps remain.
     @param activator [EN] entity that triggered the change; passed to BecomeBroken() when the light breaks.
     @param activator [RU] сущность, вызвавшая срабатывание; передаётся в BecomeBroken() при разрушении света.
[RU] Event_ToggleOnOff: обработчик триггеров со счётчиком. Увеличивает triggercount и выходит, пока счётчик не достигнет count; затем сбрасывает triggercount. Если задан breakOnTrigger, ломает свет через BecomeBroken(activator) и сбрасывает флаг; иначе переключает яркость: при currentLevel == 0 вызывает On(), иначе уменьшает currentLevel и вызывает Off() при достижении 0 либо SetLightLevel() при промежуточных ступенях.
====================
*/
	void			Event_ToggleOnOff( idEntity *activator );
/*
====================
[EN] Event_SetSoundHandles: for every targeted entity that is also an idLight, makes it share this light's sound emitter: sets target->lightParent = this, explicitly frees the target's own sound emitter, copies this light's renderEntity.referenceSound into the target's renderEntity.referenceSound and updates the target's visuals. Does nothing if this light has no referenceSound.
[RU] Event_SetSoundHandles: для каждой цели, являющейся idLight, включает совместное использование звукового эмиттера этого света: задаёт target->lightParent = this, принудительно освобождает собственный эмиттер цели, копирует referenceSound этого света в renderEntity.referenceSound цели и обновляет её визуал. Ничего не делает, если у этого света нет referenceSound.
====================
*/
	void			Event_SetSoundHandles( void );
/*
====================
[EN] Event_FadeOut: script event wrapper that calls FadeOut(time).
     @param time [EN] fade duration in seconds.
     @param time [RU] длительность затухания в секундах.
[RU] Event_FadeOut: обёртка скриптового события, вызывающая FadeOut(time).
====================
*/
	void			Event_FadeOut( float time );
/*
====================
[EN] Event_FadeIn: script event wrapper that calls FadeIn(time).
     @param time [EN] fade duration in seconds.
     @param time [RU] длительность затухания в секундах.
[RU] Event_FadeIn: обёртка скриптового события, вызывающая FadeIn(time).
====================
*/
	void			Event_FadeIn( float time );
};

#endif /* !__GAME_LIGHT_H__ */
