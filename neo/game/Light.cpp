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

// [EN] Precompiled header (must be first).
// [RU] Предкомпилированный заголовок (должен идти первым).
#include "../idlib/precompiled.h"
// [EN] End of the precompiled part.
// [RU] Конец части с предкомпилированным заголовком.
#pragma hdrstop

// [EN] Game header: idLight, idEntity, gameLocal, renderer access.
// [RU] Заголовок игры: idLight, idEntity, gameLocal, доступ к рендереру.
#include "Game_local.h"

// [EN] Section marker: idLight, a dynamic light source (lamp, flickering light, cinematic light).
// [RU] Маркер секции: idLight, динамический источник света (лампа, мигающий свет, свет для катсцен).
/*
===============================================================================

  idLight

===============================================================================
*/

// [EN] Event declarations: name (as used in scripts/spawnargs) and argument signature ("s" = string, "d" = integer, "f" = float). EV_Light_SetShader sets the light's material by name.
// [RU] Объявления событий: имя (используется в скриптах/spawnargs) и сигнатура аргументов ("s" = строка, "d" = целое, "f" = float). EV_Light_SetShader задаёт материал света по имени.
const idEventDef EV_Light_SetShader( "setShader", "s" );
// [EN] EV_Light_GetLightParm: reads one shader parameter (returns a float).
// [RU] EV_Light_GetLightParm: читает один параметр шейдера (возвращает float).
const idEventDef EV_Light_GetLightParm( "getLightParm", "d", 'f' );
// [EN] EV_Light_SetLightParm: writes one shader parameter.
// [RU] EV_Light_SetLightParm: записывает один параметр шейдера.
const idEventDef EV_Light_SetLightParm( "setLightParm", "df" );
// [EN] EV_Light_SetLightParms: writes four shader parameters (RGBA).
// [RU] EV_Light_SetLightParms: записывает четыре параметра шейдера (RGBA).
const idEventDef EV_Light_SetLightParms( "setLightParms", "ffff" );
// [EN] EV_Light_SetRadiusXYZ: sets the light radius per axis.
// [RU] EV_Light_SetRadiusXYZ: задаёт радиус света по каждой оси.
const idEventDef EV_Light_SetRadiusXYZ( "setRadiusXYZ", "fff" );
// [EN] EV_Light_SetRadius: sets the light radius uniformly.
// [RU] EV_Light_SetRadius: задаёт радиус света одинаково по всем осям.
const idEventDef EV_Light_SetRadius( "setRadius", "f" );
// [EN] EV_Light_On: turns the light on.
// [RU] EV_Light_On: включает свет.
const idEventDef EV_Light_On( "On", NULL );
// [EN] EV_Light_Off: turns the light off.
// [RU] EV_Light_Off: выключает свет.
const idEventDef EV_Light_Off( "Off", NULL );
// [EN] EV_Light_FadeOut: fades the light to black over the given time.
// [RU] EV_Light_FadeOut: плавно гасит свет до чёрного за указанное время.
const idEventDef EV_Light_FadeOut( "fadeOutLight", "f" );
// [EN] EV_Light_FadeIn: fades the light back to its color.
// [RU] EV_Light_FadeIn: плавно возвращает цвет света.
const idEventDef EV_Light_FadeIn( "fadeInLight", "f" );

// [EN] CLASS_DECLARATION: registers idLight's run-time type and the event table below; each EVENT line maps an event to its handler method.
// [RU] CLASS_DECLARATION: регистрирует тип idLight и таблицу событий ниже; каждая строка EVENT связывает событие с методом-обработчиком.
CLASS_DECLARATION( idEntity, idLight )
	EVENT( EV_Light_SetShader,		idLight::Event_SetShader )
	EVENT( EV_Light_GetLightParm,	idLight::Event_GetLightParm )
	EVENT( EV_Light_SetLightParm,	idLight::Event_SetLightParm )
	EVENT( EV_Light_SetLightParms,	idLight::Event_SetLightParms )
	EVENT( EV_Light_SetRadiusXYZ,	idLight::Event_SetRadiusXYZ )
	EVENT( EV_Light_SetRadius,		idLight::Event_SetRadius )
	EVENT( EV_Hide,					idLight::Event_Hide )
	EVENT( EV_Show,					idLight::Event_Show )
	EVENT( EV_Light_On,				idLight::Event_On )
	EVENT( EV_Light_Off,			idLight::Event_Off )
	EVENT( EV_Activate,				idLight::Event_ToggleOnOff )
	EVENT( EV_PostSpawn,			idLight::Event_SetSoundHandles )
	EVENT( EV_Light_FadeOut,		idLight::Event_FadeOut )
	EVENT( EV_Light_FadeIn,			idLight::Event_FadeIn )
END_CLASS


// [EN] Original documentation of idGameEdit::ParseSpawnArgsToRenderLight: parses light parameters from spawn args; this is the canonical parsing shared by dmap and the editor.
// [RU] Исходная документация idGameEdit::ParseSpawnArgsToRenderLight: разбирает параметры света из spawnargs; это канонический разбор, общий для dmap и редактора.
/*
================
idGameEdit::ParseSpawnArgsToRenderLight

parse the light parameters
this is the canonical renderLight parm parsing,
which should be used by dmap and the editor
================
*/
// [EN] ParseSpawnArgsToRenderLight: fills a renderLight_t from entity spawn arguments (origin, target/up/right or radius, rotation, color, shader parms, shader).
// [RU] ParseSpawnArgsToRenderLight: заполняет renderLight_t из spawnargs сущности (origin, target/up/right или радиус, поворот, цвет, параметры шейдера, шейдер).
// @param args [EN] spawn arguments / [RU] spawnargs
// @param renderLight [EN] destination structure / [RU] структура-приёмник
void idGameEdit::ParseSpawnArgsToRenderLight( const idDict *args, renderLight_t *renderLight ) {
// [EN] gotTarget/gotUp/gotRight: whether the three projection vectors were given.
// [RU] gotTarget/gotUp/gotRight: заданы ли три вектора проекции.
	bool	gotTarget, gotUp, gotRight;
// [EN] texture: name of the light material.
// [RU] texture: имя материала света.
	const char	*texture;
// [EN] color: light color parsed from "_color".
// [RU] color: цвет света из "_color".
	idVec3	color;

// [EN] Start from zero so every unused field is deterministic.
// [RU] Начать с нуля, чтобы каждое неиспользуемое поле было детерминированным.
	memset( renderLight, 0, sizeof( *renderLight ) );

// [EN] Origin: "light_origin" wins over the entity "origin".
// [RU] Позиция: "light_origin" важнее сущностного "origin".
	if (!args->GetVector("light_origin", "", renderLight->origin)) {
		args->GetVector( "origin", "", renderLight->origin );
	}

// [EN] Projection vectors of a projected (spot) light: target, up and right define its frustum.
// [RU] Векторы проекции (у spot-света): target, up и right задают его пирамиду.
	gotTarget = args->GetVector( "light_target", "", renderLight->target );
	gotUp = args->GetVector( "light_up", "", renderLight->up );
	gotRight = args->GetVector( "light_right", "", renderLight->right );
// [EN] Near start of the light volume.
// [RU] Ближнее начало объёма света.
	args->GetVector( "light_start", "0 0 0", renderLight->start );
// [EN] Optional far end; if absent the target is the end.
// [RU] Необязательный дальний конец; если его нет, концом считается target.
	if ( !args->GetVector( "light_end", "", renderLight->end ) ) {
		renderLight->end = renderLight->target;
	}

// [EN] Original comment: all of target/right/up must be given or none.
// [RU] Комментарий оригинала: target/right/up должны быть заданы все или никакие.
	// we should have all of the target/right/up or none of them
// [EN] XOR-style test: "some but not all" is detected as a mismatch.
// [RU] Проверка в духе XOR: «часть, но не все» распознаётся как несоответствие.
	if ( ( gotTarget || gotUp || gotRight ) != ( gotTarget && gotUp && gotRight ) ) {
// [EN] Report the bad light and leave the structure half-initialized.
// [RU] Сообщить о плохом свете и оставить структуру заполненной наполовину.
		gameLocal.Printf( "Light at (%f,%f,%f) has bad target info\n",
			renderLight->origin[0], renderLight->origin[1], renderLight->origin[2] );
		return;
	}

// [EN] No projection: it is a point light.
// [RU] Проекции нет: это точечный свет.
	if ( !gotTarget ) {
		renderLight->pointLight = true;

// [EN] Original comment: allow an optional relative center of light and shadow offset.
// [RU] Комментарий оригинала: необязательное смещение центра света и тени.
		// allow an optional relative center of light and shadow offset
		args->GetVector( "light_center", "0 0 0", renderLight->lightCenter );

// [EN] Original comment: create a point light.
// [RU] Комментарий оригинала: создать точечный свет.
		// create a point light
// [EN] Radius from "light_radius", or a single "light" value.
// [RU] Радиус из "light_radius", либо одно значение "light".
		if (!args->GetVector( "light_radius", "300 300 300", renderLight->lightRadius ) ) {
// [EN] radius: uniform radius in game units.
// [RU] radius: единый радиус в игровых юнитах.
			float radius;

// [EN] Legacy single-value key.
// [RU] Старое ключевое слово с одним значением.
			args->GetFloat( "light", "300", radius );
			renderLight->lightRadius[0] = renderLight->lightRadius[1] = renderLight->lightRadius[2] = radius;
		}
	}

// [EN] Original comment: rotation as a full matrix or as one yaw angle.
// [RU] Комментарий оригинала: поворот полной матрицей или одним углом yaw.
	// get the rotation matrix in either full form, or single angle form
// [EN] angles: temporary euler angles.
// [RU] angles: временные углы Эйлера.
	idAngles angles;
// [EN] mat: temporary rotation matrix.
// [RU] mat: временная матрица поворота.
	idMat3 mat;
// [EN] First try "light_rotation", then "rotation".
// [RU] Сначала попытаться взять "light_rotation", затем "rotation".
	if ( !args->GetMatrix( "light_rotation", "1 0 0 0 1 0 0 0 1", mat ) ) {
		if ( !args->GetMatrix( "rotation", "1 0 0 0 1 0 0 0 1", mat ) ) {
// [EN] Fallback: only "angle" (yaw) is used.
// [RU] Иначе: используется только "angle" (yaw).
	   		args->GetFloat( "angle", "0", angles[ 1 ] );
   			angles[ 0 ] = 0;
// [EN] Normalize the yaw to 0..360.
// [RU] Нормализовать yaw в 0..360.
			angles[ 1 ] = idMath::AngleNormalize360( angles[ 1 ] );
	   		angles[ 2 ] = 0;
			mat = angles.ToMat3();
		}
	}

// [EN] Original comment: fix degenerate identity matrices.
// [RU] Комментарий оригинала: исправить вырожденные единичные матрицы.
	// fix degenerate identity matrices
	mat[0].FixDegenerateNormal();
	mat[1].FixDegenerateNormal();
	mat[2].FixDegenerateNormal();

// [EN] Store the cleaned matrix.
// [RU] Сохранить очищенную матрицу.
	renderLight->axis = mat;

// [EN] Original comment: check for other attributes.
// [RU] Комментарий оригинала: проверить остальные атрибуты.
	// check for other attributes
// [EN] Color goes into the shader parms.
// [RU] Цвет попадает в параметры шейдера.
	args->GetVector( "_color", "1 1 1", color );
	renderLight->shaderParms[ SHADERPARM_RED ]		= color[0];
	renderLight->shaderParms[ SHADERPARM_GREEN ]	= color[1];
	renderLight->shaderParms[ SHADERPARM_BLUE ]		= color[2];
// [EN] Time scale of the light shader.
// [RU] Масштаб времени шейдера света.
	args->GetFloat( "shaderParm3", "1", renderLight->shaderParms[ SHADERPARM_TIMESCALE ] );
// [EN] Time offset: if not given, sync the shader to game time.
// [RU] Смещение времени: если не задано, синхронизировать шейдер с игровым временем.
	if ( !args->GetFloat( "shaderParm4", "0", renderLight->shaderParms[ SHADERPARM_TIMEOFFSET ] ) ) {
// [EN] Original comment: offset the start time of the shader to sync it to the game time.
// [RU] Комментарий оригинала: сместить время старта шейдера, чтобы синхронизировать его с игровым временем.
		// offset the start time of the shader to sync it to the game time
		renderLight->shaderParms[ SHADERPARM_TIMEOFFSET ] = -MS2SEC( gameLocal.time );
	}

// [EN] Remaining generic shader parms.
// [RU] Остальные общие параметры шейдера.
	args->GetFloat( "shaderParm5", "0", renderLight->shaderParms[5] );
	args->GetFloat( "shaderParm6", "0", renderLight->shaderParms[6] );
	args->GetFloat( "shaderParm7", "0", renderLight->shaderParms[ SHADERPARM_MODE ] );
// [EN] Rendering options.
// [RU] Опции отрисовки.
	args->GetBool( "noshadows", "0", renderLight->noShadows );
	args->GetBool( "nospecular", "0", renderLight->noSpecular );
	args->GetBool( "parallel", "0", renderLight->parallel );

// [EN] Material: may be missing (NULL) on purpose.
// [RU] Материал: может отсутствовать (NULL) намеренно.
	args->GetString( "texture", "lights/squarelight1", &texture );
// [EN] Original comment: allow this to be NULL.
// [RU] Комментарий оригинала: разрешить NULL.
	// allow this to be NULL
	renderLight->shader = declManager->FindMaterial( texture, false );
}

// [EN] UpdateChangeableSpawnArgs: re-applies changed spawn args to the render light/sound without respawning the entity.
// [RU] UpdateChangeableSpawnArgs: заново применяет изменённые spawnargs к свету/звуку, не пересоздавая сущность.
/*
================
idLight::UpdateChangeableSpawnArgs
================
*/
// [EN] UpdateChangeableSpawnArgs: re-parses the light and its sound.
// [RU] UpdateChangeableSpawnArgs: заново разбирает свет и его звук.
// @param source [EN] new spawn args (or NULL to use the current ones) / [RU] новые spawnargs (или NULL, чтобы взять текущие)
void idLight::UpdateChangeableSpawnArgs( const idDict *source ) {

// [EN] Let the base entity update its own parts first.
// [RU] Сначала дать базовой сущности обновить свои части.
	idEntity::UpdateChangeableSpawnArgs( source );

// [EN] If new args were given, print them (debug) and use them.
// [RU] Если переданы новые аргументы, напечатать их (отладка) и использовать.
	if ( source ) {
		source->Print();
	}
// [EN] Drop the old sound emitter.
// [RU] Освободить старый звуковой эмиттер.
	FreeSoundEmitter( true );
// [EN] Re-parse the sound and restart it if needed.
// [RU] Заново разобрать звук и перезапустить его при необходимости.
	gameEdit->ParseSpawnArgsToRefSound( source ? source : &spawnArgs, &refSound );
// [EN] Start immediately unless the sound waits for a trigger.
// [RU] Запустить сразу, если звук не ждёт триггера.
	if ( refSound.shader && !refSound.waitfortrigger ) {
		StartSoundShader( refSound.shader, SND_CHANNEL_ANY, 0, false, NULL );
	}

// [EN] Re-parse the light itself.
// [RU] Заново разобрать сам свет.
	gameEdit->ParseSpawnArgsToRenderLight( source ? source : &spawnArgs, &renderLight );

// [EN] Push the changes to the renderer.
// [RU] Отправить изменения в рендерер.
	UpdateVisuals();
}

// [EN] idLight constructor.
// [RU] Конструктор idLight.
/*
================
idLight::idLight
================
*/
// [EN] Constructor: initializes all members to neutral values.
// [RU] Конструктор: инициализирует все поля нейтральными значениями.
idLight::idLight() {
// [EN] renderLight: description of the light sent to the renderer.
// [RU] renderLight: описание света, передаваемое рендереру.
	memset( &renderLight, 0, sizeof( renderLight ) );
// [EN] localLightOrigin: light position relative to the physics object.
// [RU] localLightOrigin: позиция света относительно физического объекта.
	localLightOrigin	= vec3_zero;
// [EN] localLightAxis: light orientation relative to the physics object.
// [RU] localLightAxis: ориентация света относительно физического объекта.
	localLightAxis		= mat3_identity;
// [EN] lightDefHandle: renderer handle of the light (-1 = not in the render world).
// [RU] lightDefHandle: дескриптор света в рендерере (-1 = света нет в мире рендера).
	lightDefHandle		= -1;
// [EN] levels: number of brightness levels (how many activations until the light goes out).
// [RU] levels: число уровней яркости (сколько срабатываний до полного выключения).
	levels				= 0;
// [EN] currentLevel: remaining brightness level.
// [RU] currentLevel: оставшийся уровень яркости.
	currentLevel		= 0;
// [EN] baseColor: color at full brightness.
// [RU] baseColor: цвет на полной яркости.
	baseColor			= vec3_zero;
// [EN] breakOnTrigger: if true, the next activation breaks the light.
// [RU] breakOnTrigger: если true, следующая активация ломает свет.
	breakOnTrigger		= false;
// [EN] count: number of activations needed to toggle the light.
// [RU] count: число активаций, нужных для переключения света.
	count				= 0;
// [EN] triggercount: activations received so far.
// [RU] triggercount: получено активаций к текущему моменту.
	triggercount		= 0;
// [EN] lightParent: light whose sound this light shares (synced flicker), or NULL.
// [RU] lightParent: свет, чей звук разделяет этот свет (синхронное мигание), или NULL.
	lightParent			= NULL;
// [EN] fadeFrom/fadeTo: colors at the ends of the current fade.
// [RU] fadeFrom/fadeTo: цвета на концах текущего плавного перехода.
	fadeFrom.Set( 1, 1, 1, 1 );
// [EN] fadeTo: target color (paired with fadeFrom above).
// [RU] fadeTo: целевой цвет (пара к fadeFrom выше).
	fadeTo.Set( 1, 1, 1, 1 );
// [EN] fadeStart/fadeEnd: game times (ms) of the fade.
// [RU] fadeStart/fadeEnd: игровые времена (мс) начала и конца перехода.
	fadeStart			= 0;
// [EN] fadeEnd: end time of the fade (0 = no fade).
// [RU] fadeEnd: время конца перехода (0 = перехода нет).
	fadeEnd				= 0;
// [EN] soundWasPlaying: remember that sound must restart when the light comes back on.
// [RU] soundWasPlaying: помнит, что звук нужно перезапустить при включении света.
	soundWasPlaying		= false;
}

// [EN] idLight destructor.
// [RU] Деструктор idLight.
/*
================
idLight::~idLight
================
*/
// [EN] Destructor: removes the light from the render world.
// [RU] Деструктор: убирает свет из мира рендера.
idLight::~idLight() {
// [EN] Only if it was ever added.
// [RU] Только если он когда-либо добавлялся.
	if ( lightDefHandle != -1 ) {
// [EN] Release the renderer light.
// [RU] Освободить свет рендерера.
		gameRenderWorld->FreeLightDef( lightDefHandle );
	}
}

// [EN] idLight::Save: archives the object for the save game file.
// [RU] idLight::Save: сохраняет объект в файл сохранения.
/*
================
idLight::Save

// [EN] Original note: archives object for save game file.
// [RU] Примечание оригинала: архивирует объект для файла сохранения.
archives object for save game file
================
*/
// [EN] Save: writes every member needed to restore the light (the renderer handles are recreated on load, so they are not saved).
// [RU] Save: записывает все поля, нужные для восстановления света (дескрипторы рендерера создаются заново при загрузке, поэтому не сохраняются).
// @param savefile [EN] save writer / [RU] писатель сохранения
void idLight::Save( idSaveGame *savefile ) const {
	savefile->WriteRenderLight( renderLight );
	
// [EN] Only whether a prelight model existed is stored; its name is rebuilt from the entity name.
// [RU] Сохраняется только факт наличия prelight-модели; её имя восстанавливается из имени сущности.
	savefile->WriteBool( renderLight.prelightModel != NULL );

	savefile->WriteVec3( localLightOrigin );
	savefile->WriteMat3( localLightAxis );

	savefile->WriteString( brokenModel );
	savefile->WriteInt( levels );
	savefile->WriteInt( currentLevel );

	savefile->WriteVec3( baseColor );
	savefile->WriteBool( breakOnTrigger );
	savefile->WriteInt( count );
	savefile->WriteInt( triggercount );
	savefile->WriteObject( lightParent );

	savefile->WriteVec4( fadeFrom );
	savefile->WriteVec4( fadeTo );
	savefile->WriteInt( fadeStart );
	savefile->WriteInt( fadeEnd );
	savefile->WriteBool( soundWasPlaying );
}

// [EN] idLight::Restore: unarchives the object from the save game file.
// [RU] idLight::Restore: восстанавливает объект из файла сохранения.
/*
================
idLight::Restore

// [EN] Original note: unarchives object from save game file.
// [RU] Примечание оригинала: восстанавливает объект из файла сохранения.
unarchives object from save game file
================
*/
// [EN] Restore: reads the members back and re-registers the light with the renderer.
// [RU] Restore: читает поля обратно и заново регистрирует свет в рендерере.
// @param savefile [EN] save reader / [RU] читатель сохранения
void idLight::Restore( idRestoreGame *savefile ) {
// [EN] hadPrelightModel: whether the saved light had a prelight model.
// [RU] hadPrelightModel: была ли у сохранённого света prelight-модель.
	bool hadPrelightModel;

// [EN] Reads the render light (without the model handle, see below).
// [RU] Читает описание света (без дескриптора модели, см. ниже).
	savefile->ReadRenderLight( renderLight );

// [EN] Recreate the prelight model handle by name.
// [RU] Заново создать дескриптор prelight-модели по имени.
	savefile->ReadBool( hadPrelightModel );
	renderLight.prelightModel = renderModelManager->CheckModel( va( "_prelight_%s", name.c_str() ) );
// [EN] It was there before but is missing now: that is a bug.
// [RU] Раньше она была, а теперь пропала: это ошибка.
	if ( ( renderLight.prelightModel == NULL ) && hadPrelightModel ) {
// [EN] Fail hard in debug builds.
// [RU] Жёстко упасть в отладочной сборке.
		assert( 0 );
// [EN] With developer mode on, this is a fatal error...
// [RU] При включённом developer это фатальная ошибка...
		if ( developer.GetBool() ) {
			// we really want to know if this happens
// [EN] ...otherwise only a warning in release.
// [RU] ...иначе в релизе только предупреждение.
			gameLocal.Error( "idLight::Restore: prelightModel '_prelight_%s' not found", name.c_str() );
		} else {
			// but let it slide after release
			gameLocal.Warning( "idLight::Restore: prelightModel '_prelight_%s' not found", name.c_str() );
		}
	}

// [EN] Read the remaining members in the same order as Save.
// [RU] Прочитать остальные поля в том же порядке, что и Save.
	savefile->ReadVec3( localLightOrigin );
	savefile->ReadMat3( localLightAxis );

	savefile->ReadString( brokenModel );
	savefile->ReadInt( levels );
	savefile->ReadInt( currentLevel );

	savefile->ReadVec3( baseColor );
	savefile->ReadBool( breakOnTrigger );
	savefile->ReadInt( count );
	savefile->ReadInt( triggercount );
// [EN] The object reference is read through a cast because ReadObject takes idClass *&.
// [RU] Ссылка на объект читается через приведение, потому что ReadObject принимает idClass *&.
	savefile->ReadObject( reinterpret_cast<idClass *&>( lightParent ) );

	savefile->ReadVec4( fadeFrom );
	savefile->ReadVec4( fadeTo );
	savefile->ReadInt( fadeStart );
	savefile->ReadInt( fadeEnd );
	savefile->ReadBool( soundWasPlaying );

// [EN] The renderer handle is invalid after loading; it will be recreated on the next present.
// [RU] После загрузки дескриптор рендерера недействителен; он будет создан заново при следующей отрисовке.
	lightDefHandle = -1;

// [EN] Recompute the shader color from the restored level/color.
// [RU] Пересчитать цвет шейдера из восстановленных уровня и цвета.
	SetLightLevel();
}

// [EN] idLight::Spawn: reads the entity definition and sets the light up.
// [RU] idLight::Spawn: читает определение сущности и настраивает свет.
/*
================
idLight::Spawn
================
*/
// [EN] Spawn: parses the light, sets levels/color/health/break behavior and registers the entity.
// [RU] Spawn: разбирает свет, задаёт уровни/цвет/здоровье/поведение при поломке и регистрирует сущность.
void idLight::Spawn( void ) {
// [EN] start_off: the light begins turned off.
// [RU] start_off: свет начинается выключенным.
	bool start_off;
// [EN] needBroken: the broken model name was explicitly given.
// [RU] needBroken: имя «сломанной» модели задано явно.
	bool needBroken;
// [EN] demonic_shader: optional "evil" variant of the material.
// [RU] demonic_shader: необязательный «демонический» вариант материала.
	const char *demonic_shader;

// [EN] Original comment: parse exactly like dmap and the editor.
// [RU] Комментарий оригинала: разбирать так же, как dmap и редактор.
	// do the parsing the same way dmap and the editor do
	gameEdit->ParseSpawnArgsToRenderLight( &spawnArgs, &renderLight );

// [EN] Original comment: origin and axis must be relative to the physics object.
// [RU] Комментарий оригинала: позиция и оси должны быть относительны физического объекта.
	// we need the origin and axis relative to the physics origin/axis
// [EN] Convert the light origin into the physics object's local space (subtract then rotate by the transposed axis).
// [RU] Перевести позицию света в локальное пространство физического объекта (вычесть и повернуть транспонированной осью).
	localLightOrigin = ( renderLight.origin - GetPhysics()->GetOrigin() ) * GetPhysics()->GetAxis().Transpose();
// [EN] Same for the orientation.
// [RU] То же для ориентации.
	localLightAxis = renderLight.axis * GetPhysics()->GetAxis().Transpose();

// [EN] Original comment: set the base color from the shader parms.
// [RU] Комментарий оригинала: взять базовый цвет из параметров шейдера.
	// set the base color from the shader parms
	baseColor.Set( renderLight.shaderParms[ SHADERPARM_RED ], renderLight.shaderParms[ SHADERPARM_GREEN ], renderLight.shaderParms[ SHADERPARM_BLUE ] );

// [EN] Original comment: set the number of light levels.
// [RU] Комментарий оригинала: задать число уровней света.
	// set the number of light levels
// [EN] levels: number of activations until the light goes out.
// [RU] levels: число срабатываний до полного выключения.
	spawnArgs.GetInt( "levels", "1", levels );
// [EN] Start at full brightness.
// [RU] Начать с полной яркости.
	currentLevel = levels;
// [EN] A non-positive level count would divide by zero in SetLightLevel.
// [RU] Неположительное число уровней дало бы деление на ноль в SetLightLevel.
	if ( levels <= 0 ) {
		gameLocal.Error( "Invalid light level set on entity #%d(%s)", entityNumber, name.c_str() );
	}

// [EN] Original comment: make sure the demonic shader is cached.
// [RU] Комментарий оригинала: убедиться, что демонический шейдер закэширован.
	// make sure the demonic shader is cached
// [EN] FindType without return value just loads/caches the declaration.
// [RU] FindType без использования результата просто загружает и кэширует объявление.
	if ( spawnArgs.GetString( "mat_demonic", NULL, &demonic_shader ) ) {
		declManager->FindType( DECL_MATERIAL, demonic_shader );
	}

// [EN] Original comment: game-specific functionality, not mirrored in editor or dmap light parsing.
// [RU] Комментарий оригинала: игровая логика, которой нет в разборе света редактором и dmap.
	// game specific functionality, not mirrored in
	// editor or dmap light parsing

// [EN] Original comment: also put the light texture on the model so light flares can get the current intensity.
// [RU] Комментарий оригинала: навесить текстуру света и на модель, чтобы «вспышки» могли получить текущую яркость.
	// also put the light texture on the model, so light flares
	// can get the current intensity of the light
// [EN] referenceShader: material shared by the light and its flare model.
// [RU] referenceShader: материал, общий для света и модели-вспышки.
	renderEntity.referenceShader = renderLight.shader;

// [EN] No static light yet; it is added lazily.
// [RU] Статического света пока нет; он добавляется лениво.
	lightDefHandle = -1;		// no static version yet

// [EN] Original comment: see if an optimized shadow volume exists; the renderer ignores it after the light moves, but it may still be wrong if the game moves the light before the first present and does not clear the prelight.
// [RU] Комментарий оригинала: проверить, есть ли оптимизированный объём тени; после перемещения света рендерер его игнорирует, но он может быть неверным, если игра сдвинет свет до первого кадра и не сбросит prelight.
	// see if an optimized shadow volume exists
	// the renderer will ignore this value after a light has been moved,
	// but there may still be a chance to get it wrong if the game moves
	// a light before the first present, and doesn't clear the prelight
// [EN] prelightModel: optional precomputed shadow model of a static light.
// [RU] prelightModel: необязательная заранее вычисленная модель тени статического света.
	renderLight.prelightModel = 0;
// [EN] Only named lights can have a prelight model.
// [RU] Prelight-модель может быть только у именованного света.
	if ( name[ 0 ] ) {
		// this will return 0 if not found
// [EN] CheckModel returns 0 if the model does not exist.
// [RU] CheckModel возвращает 0, если модели нет.
		renderLight.prelightModel = renderModelManager->CheckModel( va( "_prelight_%s", name.c_str() ) );
	}

// [EN] Initial state.
// [RU] Начальное состояние.
	spawnArgs.GetBool( "start_off", "0", start_off );
	if ( start_off ) {
		Off();
	}

// [EN] health: if non-zero, the light is breakable.
// [RU] health: если не ноль, свет можно разбить.
	health = spawnArgs.GetInt( "health", "0" );
// [EN] brokenModel: the model shown after breaking.
// [RU] brokenModel: модель, показываемая после поломки.
	spawnArgs.GetString( "broken", "", brokenModel );
// [EN] breakOnTrigger: break instead of toggling on the next activation.
// [RU] breakOnTrigger: ломаться вместо переключения при следующей активации.
	spawnArgs.GetBool( "break", "0", breakOnTrigger );
// [EN] count: activations needed per toggle.
// [RU] count: активаций на одно переключение.
	spawnArgs.GetInt( "count", "1", count );

// [EN] No activations yet.
// [RU] Активаций ещё не было.
	triggercount = 0;

// [EN] No fade at start.
// [RU] В начале перехода нет.
	fadeFrom.Set( 1, 1, 1, 1 );
	fadeTo.Set( 1, 1, 1, 1 );
	fadeStart			= 0;
	fadeEnd				= 0;

// [EN] Original comment: if we have a health, make the light breakable.
// [RU] Комментарий оригинала: если задано здоровье, свет можно разбить.
	// if we have a health make light breakable
// [EN] Breakable light setup.
// [RU] Настройка «разбиваемого» света.
	if ( health ) {
// [EN] model: visual model of the light.
// [RU] model: визуальная модель света.
		idStr model = spawnArgs.GetString( "model" );		// get the visual model
// [EN] A breakable light must have a model to show.
// [RU] У разбиваемого света должна быть модель.
		if ( !model.Length() ) {
// [EN] Configuration error: abort.
// [RU] Ошибка конфигурации: прерваться.
			gameLocal.Error( "Breakable light without a model set on entity #%d(%s)", entityNumber, name.c_str() );
		}

// [EN] It can now receive damage.
// [RU] Теперь он может получать урон.
		fl.takedamage	= true;

// [EN] Original comment: see if we need to create a broken model name.
// [RU] Комментарий оригинала: проверить, нужно ли составить имя сломанной модели.
		// see if we need to create a broken model name
// [EN] Assume the name must be derived from the model name.
// [RU] Предположить, что имя нужно вывести из имени модели.
		needBroken = true;
// [EN] Only derive it if a model exists and no broken model was given.
// [RU] Выводить только если модель есть и имя сломанной не задано.
		if ( model.Length() && !brokenModel.Length() ) {
// [EN] pos: position of the file extension in the model name.
// [RU] pos: позиция расширения в имени модели.
			int	pos;

// [EN] The extension is optional.
// [RU] Расширение необязательно.
			needBroken = false;
		
// [EN] Find the last '.'.
// [RU] Найти последнюю точку.
			pos = model.Find( "." );
// [EN] No extension: insert at the end.
// [RU] Расширения нет: вставлять в конец.
			if ( pos < 0 ) {
				pos = model.Length();
			}
// [EN] base name + "_broken".
// [RU] базовое имя + "_broken".
			if ( pos > 0 ) {
// [EN] Copy the part before the dot.
// [RU] Скопировать часть до точки.
				model.Left( pos, brokenModel );
			}
// [EN] Append the suffix.
// [RU] Дописать суффикс.
			brokenModel += "_broken";
// [EN] And the original extension.
// [RU] И исходное расширение.
			if ( pos > 0 ) {
				brokenModel += &model[ pos ];
			}
		}
	
// [EN] Original comment: make sure the model gets cached.
// [RU] Комментарий оригинала: убедиться, что модель закэширована.
		// make sure the model gets cached
// [EN] CheckModel loads the model if it exists.
// [RU] CheckModel загружает модель, если она существует.
		if ( !renderModelManager->CheckModel( brokenModel ) ) {
// [EN] If the user named it explicitly, its absence is an error...
// [RU] Если имя задано явно, отсутствие модели — ошибка...
			if ( needBroken ) {
// [EN] ...otherwise silently fall back to no broken model.
// [RU] ...иначе молча остаться без сломанной модели.
				gameLocal.Error( "Model '%s' not found for entity %d(%s)", brokenModel.c_str(), entityNumber, name.c_str() );
			} else {
// [EN] Clear the name.
// [RU] Очистить имя.
				brokenModel = "";
			}
		}

// [EN] Solid unless "nonsolid" is set.
// [RU] Твёрдый, если не задан "nonsolid".
		GetPhysics()->SetContents( spawnArgs.GetBool( "nonsolid" ) ? 0 : CONTENTS_SOLID );
	
// [EN] Original comment: make sure the collision model gets cached.
// [RU] Комментарий оригинала: убедиться, что модель столкновений закэширована.
		// make sure the collision model gets cached
		idClipModel::CheckModel( brokenModel );
	}

// [EN] Run the post-spawn event at the end of this frame (sets sound handles once targets exist).
// [RU] Запустить post-spawn событие в конце кадра (оно настроит звуковые дескрипторы, когда цели уже существуют).
	PostEventMS( &EV_PostSpawn, 0 );

	UpdateVisuals();
}

// [EN] SetLightLevel: recomputes the shader color from baseColor and the current level and updates the renderer.
// [RU] SetLightLevel: пересчитывает цвет шейдера из baseColor и текущего уровня и обновляет рендерер.
/*
================
idLight::SetLightLevel
================
*/
void idLight::SetLightLevel( void ) {
// [EN] color: base color scaled by the current intensity.
// [RU] color: базовый цвет, умноженный на текущую интенсивность.
	idVec3	color;
// [EN] intensity: fraction 0..1 of full brightness.
// [RU] intensity: доля 0..1 от полной яркости.
	float	intensity;

// [EN] Linear scale between level 0 and `levels`.
// [RU] Линейный масштаб между уровнем 0 и `levels`.
	intensity = ( float )currentLevel / ( float )levels;
	color = baseColor * intensity;
	renderLight.shaderParms[ SHADERPARM_RED ]	= color[ 0 ];
	renderLight.shaderParms[ SHADERPARM_GREEN ]	= color[ 1 ];
	renderLight.shaderParms[ SHADERPARM_BLUE ]	= color[ 2 ];
	renderEntity.shaderParms[ SHADERPARM_RED ]	= color[ 0 ];
	renderEntity.shaderParms[ SHADERPARM_GREEN ]= color[ 1 ];
	renderEntity.shaderParms[ SHADERPARM_BLUE ]	= color[ 2 ];
// [EN] Push the new color to the light and the flare model.
// [RU] Отправить новый цвет в свет и модель-вспышку.
	PresentLightDefChange();
	PresentModelDefChange();
}

// [EN] GetColor (idVec3): reads the current RGB of the light.
// [RU] GetColor (idVec3): читает текущий RGB света.
/*
================
idLight::GetColor
================
*/
// [EN] GetColor: copies RGB from the shader parms.
// [RU] GetColor: копирует RGB из параметров шейдера.
// @param out [EN] receives RGB / [RU] сюда записывается RGB
void idLight::GetColor( idVec3 &out ) const {
	out[ 0 ] = renderLight.shaderParms[ SHADERPARM_RED ];
	out[ 1 ] = renderLight.shaderParms[ SHADERPARM_GREEN ];
	out[ 2 ] = renderLight.shaderParms[ SHADERPARM_BLUE ];
}

// [EN] GetColor (idVec4): reads RGBA of the light.
// [RU] GetColor (idVec4): читает RGBA света.
/*
================
idLight::GetColor
================
*/
// [EN] GetColor: copies RGBA from the shader parms.
// [RU] GetColor: копирует RGBA из параметров шейдера.
// @param out [EN] receives RGBA / [RU] сюда записывается RGBA
void idLight::GetColor( idVec4 &out ) const {
	out[ 0 ] = renderLight.shaderParms[ SHADERPARM_RED ];
	out[ 1 ] = renderLight.shaderParms[ SHADERPARM_GREEN ];
	out[ 2 ] = renderLight.shaderParms[ SHADERPARM_BLUE ];
	out[ 3 ] = renderLight.shaderParms[ SHADERPARM_ALPHA ];
}

// [EN] SetColor (RGB): changes the base color.
// [RU] SetColor (RGB): меняет базовый цвет.
/*
================
idLight::SetColor
================
*/
// [EN] SetColor: stores the color and re-applies the level.
// [RU] SetColor: сохраняет цвет и заново применяет уровень.
// @param red [EN] red 0..1 / [RU] красный 0..1
// @param green [EN] green 0..1 / [RU] зелёный 0..1
// @param blue [EN] blue 0..1 / [RU] синий 0..1
void idLight::SetColor( float red, float green, float blue ) {
	baseColor.Set( red, green, blue );
	SetLightLevel();
}

// [EN] SetColor (RGBA): changes color and alpha.
// [RU] SetColor (RGBA): меняет цвет и альфу.
/*
================
idLight::SetColor
================
*/
// [EN] SetColor: stores RGB, writes alpha to both light and model, re-applies the level.
// [RU] SetColor: сохраняет RGB, пишет альфу в свет и модель, заново применяет уровень.
// @param color [EN] RGBA color / [RU] цвет RGBA
void idLight::SetColor( const idVec4 &color ) {
	baseColor = color.ToVec3();
	renderLight.shaderParms[ SHADERPARM_ALPHA ]		= color[ 3 ];
	renderEntity.shaderParms[ SHADERPARM_ALPHA ]	= color[ 3 ];
	SetLightLevel();
}

// [EN] SetShader: changes the light's material.
// [RU] SetShader: меняет материал света.
/*
================
idLight::SetShader
================
*/
// [EN] SetShader: looks the material up (it may be missing) and updates the renderer.
// [RU] SetShader: ищет материал (может отсутствовать) и обновляет рендерер.
// @param shadername [EN] material name / [RU] имя материала
void idLight::SetShader( const char *shadername ) {
// [EN] Original comment: allow this to be NULL.
// [RU] Комментарий оригинала: разрешить NULL.
	// allow this to be NULL
	renderLight.shader = declManager->FindMaterial( shadername, false );
	PresentLightDefChange();
}

// [EN] SetLightParm: writes one shader parameter by index.
// [RU] SetLightParm: записывает один параметр шейдера по индексу.
/*
================
idLight::SetLightParm
================
*/
// [EN] SetLightParm: checks the index, stores the value and updates the renderer.
// [RU] SetLightParm: проверяет индекс, сохраняет значение и обновляет рендерер.
// @param parmnum [EN] index 0..MAX_ENTITY_SHADER_PARMS-1 / [RU] индекс 0..MAX_ENTITY_SHADER_PARMS-1
// @param value [EN] new value / [RU] новое значение
void idLight::SetLightParm( int parmnum, float value ) {
// [EN] Bounds check, an out-of-range index is a fatal script error.
// [RU] Проверка диапазона: выход за границы — фатальная ошибка скрипта.
	if ( ( parmnum < 0 ) || ( parmnum >= MAX_ENTITY_SHADER_PARMS ) ) {
		gameLocal.Error( "shader parm index (%d) out of range", parmnum );
	}

	renderLight.shaderParms[ parmnum ] = value;
	PresentLightDefChange();
}

// [EN] SetLightParms: writes the four RGBA shader parameters.
// [RU] SetLightParms: записывает четыре параметра RGBA.
/*
================
idLight::SetLightParms
================
*/
// [EN] SetLightParms: sets RGBA on both the light and its model.
// [RU] SetLightParms: задаёт RGBA и свету, и его модели.
// @param parm0 [EN] red / [RU] красный
// @param parm1 [EN] green / [RU] зелёный
// @param parm2 [EN] blue / [RU] синий
// @param parm3 [EN] alpha / [RU] альфа
void idLight::SetLightParms( float parm0, float parm1, float parm2, float parm3 ) {
	renderLight.shaderParms[ SHADERPARM_RED ]		= parm0;
	renderLight.shaderParms[ SHADERPARM_GREEN ]		= parm1;
	renderLight.shaderParms[ SHADERPARM_BLUE ]		= parm2;
	renderLight.shaderParms[ SHADERPARM_ALPHA ]		= parm3;
	renderEntity.shaderParms[ SHADERPARM_RED ]		= parm0;
	renderEntity.shaderParms[ SHADERPARM_GREEN ]	= parm1;
	renderEntity.shaderParms[ SHADERPARM_BLUE ]		= parm2;
	renderEntity.shaderParms[ SHADERPARM_ALPHA ]	= parm3;
	PresentLightDefChange();
	PresentModelDefChange();
}

// [EN] SetRadiusXYZ: sets the light volume radius per axis.
// [RU] SetRadiusXYZ: задаёт радиус объёма света по каждой оси.
/*
================
idLight::SetRadiusXYZ
================
*/
// [EN] SetRadiusXYZ: stores the three radii and updates the renderer.
// [RU] SetRadiusXYZ: сохраняет три радиуса и обновляет рендерер.
// @param x [EN] radius on X / [RU] радиус по X
// @param y [EN] radius on Y / [RU] радиус по Y
// @param z [EN] radius on Z / [RU] радиус по Z
void idLight::SetRadiusXYZ( float x, float y, float z ) {
	renderLight.lightRadius[0] = x;
	renderLight.lightRadius[1] = y;
	renderLight.lightRadius[2] = z;
	PresentLightDefChange();
}

// [EN] SetRadius: sets the same radius on all axes.
// [RU] SetRadius: задаёт одинаковый радиус по всем осям.
/*
================
idLight::SetRadius
================
*/
// [EN] SetRadius: stores the radius and updates the renderer.
// [RU] SetRadius: сохраняет радиус и обновляет рендерер.
// @param radius [EN] radius in game units / [RU] радиус в игровых юнитах
void idLight::SetRadius( float radius ) {
	renderLight.lightRadius[0] = renderLight.lightRadius[1] = renderLight.lightRadius[2] = radius;
	PresentLightDefChange();
}

// [EN] On: turns the light fully on.
// [RU] On: полностью включает свет.
/*
================
idLight::On
================
*/
// [EN] On: restores the full level, restarts the sound if needed and refreshes the renderer.
// [RU] On: восстанавливает полный уровень, при необходимости перезапускает звук и обновляет рендерер.
void idLight::On( void ) {
// [EN] Full brightness.
// [RU] Полная яркость.
	currentLevel = levels;
// [EN] Original comment: offset the start time of the shader to sync it to the game time.
// [RU] Комментарий оригинала: сместить время старта шейдера, чтобы синхронизировать его с игровым временем.
	// offset the start time of the shader to sync it to the game time
// [EN] Negative game time as the shader time offset.
// [RU] Отрицательное игровое время как смещение шейдера.
	renderLight.shaderParms[ SHADERPARM_TIMEOFFSET ] = -MS2SEC( gameLocal.time );
// [EN] Restart the sound if it was stopped or waits for a trigger.
// [RU] Перезапустить звук, если он был остановлен или ждёт триггера.
	if ( ( soundWasPlaying || refSound.waitfortrigger ) && refSound.shader ) {
		StartSoundShader( refSound.shader, SND_CHANNEL_ANY, 0, false, NULL );
		soundWasPlaying = false;
	}
	SetLightLevel();
	BecomeActive( TH_UPDATEVISUALS );
}

// [EN] Off: turns the light off.
// [RU] Off: выключает свет.
/*
================
idLight::Off
================
*/
// [EN] Off: zero level, stops the sound and lets the renderer show the change.
// [RU] Off: нулевой уровень, остановка звука и обновление рендерера.
void idLight::Off( void ) {
	currentLevel = 0;
// [EN] Original comment: kill any sound it was making.
// [RU] Комментарий оригинала: прекратить звук, который издавался.
	// kill any sound it was making
// [EN] Only if it is actually playing.
// [RU] Только если он действительно играет.
	if ( refSound.referenceSound && refSound.referenceSound->CurrentlyPlaying() ) {
// [EN] Stop all channels.
// [RU] Остановить все каналы.
		StopSound( SND_CHANNEL_ANY, false );
// [EN] Remember it, so On() can restart it.
// [RU] Запомнить это, чтобы On() мог перезапустить звук.
		soundWasPlaying = true;
	}
	SetLightLevel();
	BecomeActive( TH_UPDATEVISUALS );
}

// [EN] Fade: smoothly changes the color over fadeTime seconds.
// [RU] Fade: плавно меняет цвет за fadeTime секунд.
/*
================
idLight::Fade
================
*/
// @param to [EN] target color / [RU] целевой цвет
// @param fadeTime [EN] duration in seconds / [RU] длительность в секундах
// [EN] Start from the current color and interpolate to `to`.
// [RU] Начать с текущего цвета и интерполировать к `to`.
void idLight::Fade( const idVec4 &to, float fadeTime ) {
	GetColor( fadeFrom );
	fadeTo = to;
// [EN] Timestamps in milliseconds.
// [RU] Метки времени в миллисекундах.
	fadeStart = gameLocal.time;
	fadeEnd = gameLocal.time + SEC2MS( fadeTime );
// [EN] Need Think() calls during the fade.
// [RU] На время перехода нужны вызовы Think().
	BecomeActive( TH_THINK );
}

// [EN] FadeOut: fades to black.
// [RU] FadeOut: плавно гасит до чёрного.
// @param time [EN] duration in seconds / [RU] длительность в секундах
/*
================
idLight::FadeOut
================
*/
// [EN] Delegate with the black color.
// [RU] Делегировать с чёрным цветом.
void idLight::FadeOut( float time ) {
	Fade( colorBlack, time );
}

// [EN] FadeIn: fades back to the spawn color.
// [RU] FadeIn: плавно возвращает цвет из spawnargs.
// @param time [EN] duration in seconds / [RU] длительность в секундах
/*
================
idLight::FadeIn
================
*/
// [EN] FadeIn: restores the full level and fades from black to "_color".
// [RU] FadeIn: восстанавливает полный уровень и плавно переходит от чёрного к "_color".
void idLight::FadeIn( float time ) {
// [EN] color: spawn color (RGB).
// [RU] color: цвет из spawnargs (RGB).
	idVec3 color;
// [EN] color4: the same color with alpha 1.
// [RU] color4: тот же цвет с альфой 1.
	idVec4 color4;

// [EN] Full brightness while fading in.
// [RU] Полная яркость на время появления.
	currentLevel = levels;
// [EN] Read "_color" from the spawn args.
// [RU] Прочитать "_color" из spawnargs.
	spawnArgs.GetVector( "_color", "1 1 1", color );
	color4.Set( color.x, color.y, color.z, 1.0f );
	Fade( color4, time );
}

// [EN] Killed: called when the light takes lethal damage.
// [RU] Killed: вызывается, когда свет получает смертельный урон.
/*
================
idLight::Killed
================
*/
// [EN] Killed: forwards to BecomeBroken (the damage parameters are not needed here).
// [RU] Killed: передаёт работу в BecomeBroken (параметры урона здесь не нужны).
// @param inflictor [EN] what caused the damage / [RU] что нанесло урон
// @param attacker [EN] who caused it / [RU] кто нанёс
// @param damage [EN] amount / [RU] величина
// @param dir [EN] direction / [RU] направление
// @param location [EN] hit location index / [RU] индекс места попадания
void idLight::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	BecomeBroken( attacker );
}

// [EN] BecomeBroken: the light has been destroyed.
// [RU] BecomeBroken: свет уничтожен.
/*
================
idLight::BecomeBroken
================
*/
// [EN] BecomeBroken: swaps to the broken model, optionally applies radius damage, plays the broken sound and shader.
// [RU] BecomeBroken: меняет модель на сломанную, при необходимости наносит урон по радиусу, проигрывает звук и шейдер поломки.
// @param activator [EN] entity that broke it / [RU] сущность, разбившая его
void idLight::BecomeBroken( idEntity *activator ) {
// [EN] damageDefName: damage definition applied when breaking.
// [RU] damageDefName: определение урона, применяемого при поломке.
	const char *damageDefName;

// [EN] It can no longer be damaged.
// [RU] Больше его нельзя повредить.
	fl.takedamage = false;

// [EN] There is a dedicated broken model: show it and update collision.
// [RU] Есть специальная сломанная модель: показать её и обновить столкновения.
	if ( brokenModel.Length() ) {
		SetModel( brokenModel );

// [EN] Solid broken piece unless the light is non-solid.
// [RU] Сломанный кусок твёрдый, если свет не помечен как нетвёрдый.
		if ( !spawnArgs.GetBool( "nonsolid" ) ) {
// [EN] New collision model from the broken model.
// [RU] Новая модель столкновений из сломанной модели.
			GetPhysics()->SetClipModel( new idClipModel( brokenModel.c_str() ), 1.0f );
			GetPhysics()->SetContents( CONTENTS_SOLID );
		}
// [EN] Otherwise optionally hide the model entirely.
// [RU] Иначе при желании полностью спрятать модель.
	} else if ( spawnArgs.GetBool( "hideModelOnBreak" ) ) {
		SetModel( "" );
		GetPhysics()->SetContents( 0 );
	}

// [EN] Damage and event only on the server (clients receive it through the event).
// [RU] Урон и событие только на сервере (клиенты получают это через событие).
	if ( gameLocal.isServer ) {

// [EN] Tell clients to break the light too.
// [RU] Сообщить клиентам, что свет тоже разбит.
		ServerSendEvent( EVENT_BECOMEBROKEN, NULL, true, -1 );

// [EN] Optional explosion damage.
// [RU] Необязательный урон взрыва.
		if ( spawnArgs.GetString( "def_damage", "", &damageDefName ) ) {
// @param origin [EN] center of the damage / [RU] центр урона
// [EN] Damage center = render origin plus the center of the bounding box in world space.
// [RU] Центр урона = позиция рендера плюс центр рамки в мировых координатах.
			idVec3 origin = renderEntity.origin + renderEntity.bounds.GetCenter() * renderEntity.axis;
// [EN] Radius damage around that point.
// [RU] Урон по радиусу вокруг этой точки.
			gameLocal.RadiusDamage( origin, activator, activator, this, this, damageDefName );
		}

	}

// [EN] Notify entities targeted by this light.
// [RU] Оповестить сущности, на которые нацелен этот свет.
		ActivateTargets( activator );

// [EN] Original comment: offset the shader start time to sync it to the game time.
// [RU] Комментарий оригинала: сместить время старта шейдера, чтобы синхронизировать его с игровым временем.
	// offset the start time of the shader to sync it to the game time
	renderEntity.shaderParms[ SHADERPARM_TIMEOFFSET ] = -MS2SEC( gameLocal.time );
	renderLight.shaderParms[ SHADERPARM_TIMEOFFSET ] = -MS2SEC( gameLocal.time );

// [EN] Original comment: set the state parm (1 = broken).
// [RU] Комментарий оригинала: задать параметр состояния (1 = сломан).
	// set the state parm
	renderEntity.shaderParms[ SHADERPARM_MODE ] = 1;
	renderLight.shaderParms[ SHADERPARM_MODE ] = 1;

// [EN] Original comment: if the light has a sound, either start the alternate (broken) sound or stop it.
// [RU] Комментарий оригинала: если у света есть звук, запустить альтернативный (сломанный) или остановить его.
	// if the light has a sound, either start the alternate (broken) sound, or stop the sound
// [EN] parm: name of the broken sound.
// [RU] parm: имя звука поломки.
	const char *parm = spawnArgs.GetString( "snd_broken" );
// [EN] Only if there is something to play.
// [RU] Только если есть что проигрывать.
	if ( refSound.shader || ( parm && *parm ) ) {
// [EN] Stop the normal sound first.
// [RU] Сначала остановить обычный звук.
		StopSound( SND_CHANNEL_ANY, false );
// [EN] Alternate sound: the shader's alt sound or the "snd_broken" one.
// [RU] Альтернативный звук: alt-звук шейдера или "snd_broken".
		const idSoundShader *alternate = refSound.shader ? refSound.shader->GetAltSound() : declManager->FindSound( parm );
// [EN] If one exists, start it.
// [RU] Если он есть, запустить.
		if ( alternate ) {
// [EN] Original comment: start it with no diversity, so the lead-in break sound plays.
// [RU] Комментарий оригинала: запустить без вариаций, чтобы проигрался вводный звук поломки.
			// start it with no diversity, so the leadin break sound plays
// [EN] Diversity 0.0 and channel 0: deterministic start.
// [RU] Разнообразие 0.0 и канал 0: детерминированный запуск.
			refSound.referenceSound->StartSound( alternate, SND_CHANNEL_ANY, 0.0, 0 );
		}
	}

// [EN] Optional broken material.
// [RU] Необязательный материал поломки.
	parm = spawnArgs.GetString( "mtr_broken" );
// [EN] Apply it when set.
// [RU] Применить, если задан.
	if ( parm && *parm ) {
		SetShader( parm );
	}

// [EN] Refresh the render model/light.
// [RU] Обновить модель и свет рендера.
	UpdateVisuals();
}

// [EN] PresentLightDefChange: sends the current renderLight to the render world.
// [RU] PresentLightDefChange: отправляет текущий renderLight в мир рендера.
/*
================
idLight::PresentLightDefChange
================
*/
// [EN] PresentLightDefChange: updates an existing light or adds it the first time.
// [RU] PresentLightDefChange: обновляет существующий свет или добавляет его в первый раз.
void idLight::PresentLightDefChange( void ) {
// [EN] Original comment: let the renderer apply it to the world.
// [RU] Комментарий оригинала: пусть рендерер применит это к миру.
	// let the renderer apply it to the world
	if ( ( lightDefHandle != -1 ) ) {
		gameRenderWorld->UpdateLightDef( lightDefHandle, &renderLight );
	} else {
		lightDefHandle = gameRenderWorld->AddLightDef( &renderLight );
	}
}

// [EN] PresentModelDefChange: sends the flare model (renderEntity) to the render world.
// [RU] PresentModelDefChange: отправляет модель-вспышку (renderEntity) в мир рендера.
/*
================
idLight::PresentModelDefChange
================
*/
void idLight::PresentModelDefChange( void ) {

// [EN] Nothing to draw if the model is missing or hidden.
// [RU] Нечего рисовать, если модели нет или она скрыта.
	if ( !renderEntity.hModel || IsHidden() ) {
		return;
	}

// [EN] Original comment: add to refresh list.
// [RU] Комментарий оригинала: добавить в список обновления.
	// add to refresh list
	if ( modelDefHandle == -1 ) {
		modelDefHandle = gameRenderWorld->AddEntityDef( &renderEntity );
	} else {
		gameRenderWorld->UpdateEntityDef( modelDefHandle, &renderEntity );
	}
}

// [EN] Present: called every frame while the entity is visible.
// [RU] Present: вызывается каждый кадр, пока сущность видима.
/*
================
idLight::Present
================
*/
// [EN] Present: updates the light/model transforms and pushes them to the renderer.
// [RU] Present: обновляет трансформации света и модели и отправляет их в рендерер.
void idLight::Present( void ) {
// [EN] Original comment: don't present to the renderer if the entity hasn't changed.
// [RU] Комментарий оригинала: не отрисовывать, если сущность не изменилась.
	// don't present to the renderer if the entity hasn't changed
// [EN] TH_UPDATEVISUALS is cleared after presenting, so this is a cheap early-out.
// [RU] TH_UPDATEVISUALS сбрасывается после отрисовки, поэтому это дешёвый ранний выход.
	if ( !( thinkFlags & TH_UPDATEVISUALS ) ) {
		return;
	}

// [EN] Original comment: add the model.
// [RU] Комментарий оригинала: добавить модель.
	// add the model
	idEntity::Present();

// [EN] Original comment: current transformation.
// [RU] Комментарий оригинала: текущая трансформация.
	// current transformation
// [EN] World axis = local light axis rotated by the physics axis.
// [RU] Мировая ось = локальная ось света, повёрнутая осью физики.
	renderLight.axis	= localLightAxis * GetPhysics()->GetAxis();
// [EN] World origin = physics origin plus the rotated local offset.
// [RU] Мировая позиция = позиция физики плюс повёрнутое локальное смещение.
	renderLight.origin  = GetPhysics()->GetOrigin() + GetPhysics()->GetAxis() * localLightOrigin;

// [EN] Original comment: reference the sound for shader-synced effects.
// [RU] Комментарий оригинала: сослаться на звук для эффектов, синхронизированных с шейдером.
	// reference the sound for shader synced effects
// [EN] If this light shares another light's sound, use its emitter.
// [RU] Если свет делит звук с другим светом, использовать его эмиттер.
	if ( lightParent ) {
		renderLight.referenceSound = lightParent->GetSoundEmitter();
		renderEntity.referenceSound = lightParent->GetSoundEmitter();
	}
	else {
		renderLight.referenceSound = refSound.referenceSound;
		renderEntity.referenceSound = refSound.referenceSound;
	}

// [EN] Original comment: update the renderLight and renderEntity to render the light and flare.
// [RU] Комментарий оригинала: обновить renderLight и renderEntity, чтобы нарисовать свет и вспышку.
	// update the renderLight and renderEntity to render the light and flare
	PresentLightDefChange();
	PresentModelDefChange();
}

// [EN] Think: per-frame update of the light.
// [RU] Think: обновление света каждый кадр.
/*
================
idLight::Think
================
*/
// [EN] Think: handles fades, then physics and presentation.
// [RU] Think: обрабатывает затухание, затем физику и отрисовку.
void idLight::Think( void ) {
// [EN] color: interpolated fade color.
// [RU] color: интерполированный цвет перехода.
	idVec4 color;

// [EN] Only while the entity is thinking.
// [RU] Только пока сущность «думает».
	if ( thinkFlags & TH_THINK ) {
// [EN] A fade is active if it has an end time.
// [RU] Переход активен, если у него есть время конца.
		if ( fadeEnd > 0 ) {
// [EN] Still fading: interpolate.
// [RU] Переход ещё идёт: интерполировать.
			if ( gameLocal.time < fadeEnd ) {
// [EN] Linear interpolation between fadeFrom and fadeTo.
// [RU] Линейная интерполяция между fadeFrom и fadeTo.
				color.Lerp( fadeFrom, fadeTo, ( float )( gameLocal.time - fadeStart ) / ( float )( fadeEnd - fadeStart ) );
// [EN] Fade finished:
// [RU] Переход завершён:
			} else {
// [EN] snap to the final color,
// [RU] принять конечный цвет,
				color = fadeTo;
// [EN] clear the fade state,
// [RU] очистить состояние перехода,
				fadeEnd = 0;
// [EN] stop thinking every frame.
// [RU] перестать думать каждый кадр.
				BecomeInactive( TH_THINK );
			}
// [EN] Apply the interpolated color.
// [RU] Применить интерполированный цвет.
			SetColor( color );
		}
	}

// [EN] Always run physics and present.
// [RU] Всегда обсчитать физику и отрисовать.
	RunPhysics();
	Present();
}

// [EN] GetPhysicsToSoundTransform: tells the audio system where the light is.
// [RU] GetPhysicsToSoundTransform: сообщает звуковой системе, где находится свет.
/*
================
idLight::GetPhysicsToSoundTransform
================
*/
// [EN] GetPhysicsToSoundTransform: returns the position/axis for attached sounds.
// [RU] GetPhysicsToSoundTransform: возвращает позицию/ось для привязанных звуков.
// @param origin [EN] receives the world position / [RU] сюда записывается мировая позиция
// @param axis [EN] receives the world axis / [RU] сюда записывается мировая ось
// @return [EN] always true (the transform is valid) / [RU] всегда true (трансформация задана)
bool idLight::GetPhysicsToSoundTransform( idVec3 &origin, idMat3 &axis ) {
// [EN] Position = local light origin plus the light center offset.
// [RU] Позиция = локальная позиция света плюс смещение центра света.
	origin = localLightOrigin + renderLight.lightCenter;
// [EN] Axis = local axis rotated by the physics axis.
// [RU] Ось = локальная ось, повёрнутая осью физики.
	axis = localLightAxis * GetPhysics()->GetAxis();
	return true;
}

// [EN] FreeLightDef: removes the light from the render world.
// [RU] FreeLightDef: убирает свет из мира рендера.
/*
================
idLight::FreeLightDef
================
*/
// [EN] FreeLightDef: frees the handle if it exists.
// [RU] FreeLightDef: освобождает дескриптор, если он есть.
void idLight::FreeLightDef( void ) {
	if ( lightDefHandle != -1 ) {
		gameRenderWorld->FreeLightDef( lightDefHandle );
		lightDefHandle = -1;
	}
}

// [EN] SaveState: copies the spawn args into a dictionary for editor/state dumps.
// [RU] SaveState: копирует spawnargs в словарь для дампов редактора/состояния.
/*
================
idLight::SaveState
================
*/
// [EN] SaveState: copies all non-editor, non-parse spawn args into args.
// [RU] SaveState: копирует все spawnargs, кроме editor_ и parse_, в args.
// @param args [EN] destination dictionary / [RU] словарь-приёмник
void idLight::SaveState( idDict *args ) {
// [EN] c: number of key/value pairs.
// [RU] c: число пар ключ/значение.
	int i, c = spawnArgs.GetNumKeyVals();
// [EN] Loop over all pairs.
// [RU] Обойти все пары.
	for ( i = 0; i < c; i++ ) {
// [EN] pv: current pair.
// [RU] pv: текущая пара.
		const idKeyValue *pv = spawnArgs.GetKeyVal(i);
// [EN] Skip editor-only and parse-time keys.
// [RU] Пропустить ключи только для редактора и ключи времени разбора.
		if ( pv->GetKey().Find( "editor_", false ) >= 0 || pv->GetKey().Find( "parse_", false ) >= 0 ) {
			continue;
		}
// [EN] Copy the rest.
// [RU] Скопировать остальное.
		args->Set( pv->GetKey(), pv->GetValue() );
	}
}

// [EN] ShowEditingDialog: opens the light or sound editing tool for this entity.
// [RU] ShowEditingDialog: открывает инструмент редактирования света или звука для этой сущности.
/*
===============
idLight::ShowEditingDialog
===============
*/
// [EN] ShowEditingDialog: chooses the light editor when g_editEntityMode == 1, otherwise the sound editor.
// [RU] ShowEditingDialog: выбирает редактор света при g_editEntityMode == 1, иначе редактор звука.
void idLight::ShowEditingDialog( void ) {
// [EN] Mode 1 = editing lights.
// [RU] Режим 1 = редактирование света.
	if ( g_editEntityMode.GetInteger() == 1 ) {
// [EN] Open the light editor.
// [RU] Открыть редактор света.
		common->InitTool( EDITOR_LIGHT, &spawnArgs );
// [EN] Otherwise the sound editor.
// [RU] Иначе редактор звука.
	} else {
// [EN] Open the sound editor.
// [RU] Открыть редактор звука.
		common->InitTool( EDITOR_SOUND, &spawnArgs );
	}
}

// [EN] Event_SetShader: script event wrapper.
// [RU] Event_SetShader: обёртка события скрипта.
/*
================
idLight::Event_SetShader
================
*/
// [EN] Event_SetShader: calls SetShader.
// [RU] Event_SetShader: вызывает SetShader.
// @param shadername [EN] material name / [RU] имя материала
void idLight::Event_SetShader( const char *shadername ) {
	SetShader( shadername );
}

// [EN] Event_GetLightParm: script event wrapper.
// [RU] Event_GetLightParm: обёртка события скрипта.
/*
================
idLight::Event_GetLightParm
================
*/
// [EN] Event_GetLightParm: validates the index and returns the parameter to the script.
// [RU] Event_GetLightParm: проверяет индекс и возвращает параметр в скрипт.
// @param parmnum [EN] shader parm index / [RU] индекс параметра шейдера
void idLight::Event_GetLightParm( int parmnum ) {
// [EN] Range check.
// [RU] Проверка диапазона.
	if ( ( parmnum < 0 ) || ( parmnum >= MAX_ENTITY_SHADER_PARMS ) ) {
		gameLocal.Error( "shader parm index (%d) out of range", parmnum );
	}

// [EN] Return the value to the calling script thread.
// [RU] Вернуть значение вызвавшему потоку скрипта.
	idThread::ReturnFloat( renderLight.shaderParms[ parmnum ] );
}

// [EN] Event_SetLightParm: script event wrapper.
// [RU] Event_SetLightParm: обёртка события скрипта.
/*
================
idLight::Event_SetLightParm
================
*/
// [EN] Event_SetLightParm: calls SetLightParm.
// [RU] Event_SetLightParm: вызывает SetLightParm.
// @param parmnum [EN] shader parm index / [RU] индекс параметра шейдера
// @param value [EN] new value / [RU] новое значение
void idLight::Event_SetLightParm( int parmnum, float value ) {
	SetLightParm( parmnum, value );
}

// [EN] Event_SetLightParms: script event wrapper.
// [RU] Event_SetLightParms: обёртка события скрипта.
/*
================
idLight::Event_SetLightParms
================
*/
// [EN] Event_SetLightParms: calls SetLightParms.
// [RU] Event_SetLightParms: вызывает SetLightParms.
// @param parm0 [EN] red / [RU] красный
// @param parm1 [EN] green / [RU] зелёный
// @param parm2 [EN] blue / [RU] синий
// @param parm3 [EN] alpha / [RU] альфа
void idLight::Event_SetLightParms( float parm0, float parm1, float parm2, float parm3 ) {
	SetLightParms( parm0, parm1, parm2, parm3 );
}

// [EN] Event_SetRadiusXYZ: script event wrapper.
// [RU] Event_SetRadiusXYZ: обёртка события скрипта.
/*
================
idLight::Event_SetRadiusXYZ
================
*/
// [EN] Event_SetRadiusXYZ: calls SetRadiusXYZ.
// [RU] Event_SetRadiusXYZ: вызывает SetRadiusXYZ.
// @param x [EN] radius on X / [RU] радиус по X
// @param y [EN] radius on Y / [RU] радиус по Y
// @param z [EN] radius on Z / [RU] радиус по Z
void idLight::Event_SetRadiusXYZ( float x, float y, float z ) {
	SetRadiusXYZ( x, y, z );
}

// [EN] Event_SetRadius: script event wrapper.
// [RU] Event_SetRadius: обёртка события скрипта.
/*
================
idLight::Event_SetRadius
================
*/
// [EN] Event_SetRadius: calls SetRadius.
// [RU] Event_SetRadius: вызывает SetRadius.
// @param radius [EN] radius / [RU] радиус
void idLight::Event_SetRadius( float radius ) {
	SetRadius( radius );
}

// [EN] Event_Hide: hides the light model and turns the light off.
// [RU] Event_Hide: скрывает модель света и выключает свет.
/*
================
idLight::Event_Hide
================
*/
// [EN] Event_Hide: hide, refresh the model, then switch off.
// [RU] Event_Hide: скрыть, обновить модель, затем выключить.
void idLight::Event_Hide( void ) {
	Hide();
	PresentModelDefChange();
	Off();
}

// [EN] Event_Show: shows the light again and turns it on.
// [RU] Event_Show: снова показывает свет и включает его.
/*
================
idLight::Event_Show
================
*/
// [EN] Event_Show: show, refresh the model, then switch on.
// [RU] Event_Show: показать, обновить модель, затем включить.
void idLight::Event_Show( void ) {
	Show();
	PresentModelDefChange();
	On();
}

// [EN] Event_On: script event wrapper.
// [RU] Event_On: обёртка события скрипта.
/*
================
idLight::Event_On
================
*/
// [EN] Event_On: calls On.
// [RU] Event_On: вызывает On.
void idLight::Event_On( void ) {
	On();
}

// [EN] Event_Off: script event wrapper.
// [RU] Event_Off: обёртка события скрипта.
/*
================
idLight::Event_Off
================
*/
// [EN] Event_Off: calls Off.
// [RU] Event_Off: вызывает Off.
void idLight::Event_Off( void ) {
	Off();
}

// [EN] Event_ToggleOnOff: activation handler (also used by triggers).
// [RU] Event_ToggleOnOff: обработчик активации (используется и триггерами).
/*
================
idLight::Event_ToggleOnOff
================
*/
// [EN] Event_ToggleOnOff: counts activations and lowers the level by one, breaking the light if configured.
// [RU] Event_ToggleOnOff: считает активации и понижает уровень на один, разбивая свет при необходимости.
// @param activator [EN] entity that activated it / [RU] активировавшая сущность
void idLight::Event_ToggleOnOff( idEntity *activator ) {
// [EN] One more activation.
// [RU] Ещё одна активация.
	triggercount++;
// [EN] Not enough activations to toggle yet.
// [RU] Активаций ещё недостаточно для переключения.
	if ( triggercount < count ) {
		return;
	}

// [EN] Original comment: reset trigger count.
// [RU] Комментарий оригинала: сбросить счётчик активаций.
	// reset trigger count
	triggercount = 0;

// [EN] Break instead of toggle?
// [RU] Разбить вместо переключения?
	if ( breakOnTrigger ) {
// [EN] Break it and clear the flag.
// [RU] Разбить и сбросить флаг.
		BecomeBroken( activator );
		breakOnTrigger = false;
		return;
	}

// [EN] Currently off: turn fully on.
// [RU] Сейчас выключен: включить на полную.
	if ( !currentLevel ) {
// [EN] Turn on.
// [RU] Включить.
		On();
	}
// [EN] Currently on: drop one level.
// [RU] Сейчас включён: понизить уровень на один.
	else {
// [EN] Lower the level.
// [RU] Понизить уровень.
		currentLevel--;
// [EN] Last level: switch off (also stops sound).
// [RU] Последний уровень: выключить (и остановить звук).
		if ( !currentLevel ) {
			Off();
		}
// [EN] Still some brightness left: just refresh.
// [RU] Яркость ещё осталась: просто обновить.
		else {
			SetLightLevel();
		}
	}
}

// [EN] Event_SetSoundHandles: shares one sound definition among all targeted lights.
// [RU] Event_SetSoundHandles: делит одно определение звука между всеми целевыми светильниками.
/*
================
idLight::Event_SetSoundHandles

// [EN] Original note: set the same sound def handle on all targeted lights.
// [RU] Примечание оригинала: задать один и тот же дескриптор звука всем целевым светильникам.
  set the same sound def handle on all targeted lights
================
*/
// [EN] Event_SetSoundHandles: runs after spawn; for each target light it makes this light the parent and copies the sound reference.
// [RU] Event_SetSoundHandles: выполняется после спавна; для каждого целевого света делает этот свет родителем и копирует ссылку на звук.
void idLight::Event_SetSoundHandles( void ) {
// [EN] i: target index.
// [RU] i: индекс цели.
	int i;
// [EN] targetEnt: current target entity.
// [RU] targetEnt: текущая целевая сущность.
	idEntity *targetEnt;

// [EN] Nothing to share without a sound emitter.
// [RU] Нечего делить без звукового эмиттера.
	if ( !refSound.referenceSound ) {
		return;
	}

// [EN] Walk all targets.
// [RU] Обойти все цели.
	for ( i = 0; i < targets.Num(); i++ ) {
// [EN] Resolve the entity pointer.
// [RU] Получить сущность по указателю.
		targetEnt = targets[ i ].GetEntity();
// [EN] Only lights matter.
// [RU] Интересны только света.
		if ( targetEnt && targetEnt->IsType( idLight::Type ) ) {
// [EN] light: the target as an idLight.
// [RU] light: цель как idLight.
			idLight	*light = static_cast<idLight*>(targetEnt);
// [EN] Parent link makes the target use this light's sound.
// [RU] Ссылка на родителя заставляет цель использовать звук этого света.
			light->lightParent = this;

// [EN] Original comment: explicitly delete any sounds on the entity.
// [RU] Комментарий оригинала: явно удалить все звуки у сущности.
			// explicitly delete any sounds on the entity
			light->FreeSoundEmitter( true );

// [EN] Original comment: manually set the refSound to this light's refSound.
// [RU] Комментарий оригинала: вручную задать refSound этого света.
			// manually set the refSound to this light's refSound
			light->renderEntity.referenceSound = renderEntity.referenceSound;

// [EN] Original comment: update the renderEntity to the renderer.
// [RU] Комментарий оригинала: обновить renderEntity в рендерере.
			// update the renderEntity to the renderer
			light->UpdateVisuals();
		}
	}
}

// [EN] Event_FadeOut: script event wrapper.
// [RU] Event_FadeOut: обёртка события скрипта.
/*
================
idLight::Event_FadeOut
================
*/
// [EN] Event_FadeOut: calls FadeOut.
// [RU] Event_FadeOut: вызывает FadeOut.
// @param time [EN] fade duration in seconds / [RU] длительность перехода в секундах
void idLight::Event_FadeOut( float time ) {
	FadeOut( time );
}

// [EN] Event_FadeIn: script event wrapper.
// [RU] Event_FadeIn: обёртка события скрипта.
/*
================
idLight::Event_FadeIn
================
*/
// [EN] Event_FadeIn: calls FadeIn.
// [RU] Event_FadeIn: вызывает FadeIn.
// @param time [EN] fade duration in seconds / [RU] длительность перехода в секундах
void idLight::Event_FadeIn( float time ) {
	FadeIn( time );
}

// [EN] ClientPredictionThink: client-side version of Think for prediction.
// [RU] ClientPredictionThink: клиентская версия Think для предсказания.
/*
================
idLight::ClientPredictionThink
================
*/
// [EN] ClientPredictionThink: reuses the normal Think.
// [RU] ClientPredictionThink: повторно использует обычный Think.
void idLight::ClientPredictionThink( void ) {
	Think();
}

// [EN] WriteToSnapshot: serializes the light into a network snapshot.
// [RU] WriteToSnapshot: сериализует свет в сетевой снапшот.
/*
================
idLight::WriteToSnapshot
================
*/
// [EN] WriteToSnapshot: writes physics, bind info and the light/model shader parms needed on clients.
// [RU] WriteToSnapshot: пишет физику, привязку и параметры шейдера света/модели, нужные клиентам.
// @param msg [EN] message being filled / [RU] заполняемое сообщение
void idLight::WriteToSnapshot( idBitMsgDelta &msg ) const {

// [EN] Physics state first.
// [RU] Сначала состояние физики.
	GetPhysics()->WriteToSnapshot( msg );
// [EN] Then the parent/bind information.
// [RU] Затем информация о привязке к родителю.
	WriteBindToSnapshot( msg );

// [EN] Brightness level (one byte).
// [RU] Уровень яркости (один байт).
	msg.WriteByte( currentLevel );
// [EN] Base color packed into a 32-bit integer.
// [RU] Базовый цвет, упакованный в 32-битное целое.
	msg.WriteLong( PackColor( baseColor ) );
// [EN] Disabled: the parent entity number is not sent; it is restored differently.
// [RU] Отключено: номер родительской сущности не передаётся; он восстанавливается иначе.
	// msg.WriteBits( lightParent.GetEntityNum(), GENTITYNUM_BITS );

// [EN] Disabled block: fade data is only useful for prediction and costs bandwidth.
// [RU] Отключённый блок: данные перехода нужны только для предсказания и стоят трафика.
/*	// only helps prediction
	msg.WriteLong( PackColor( fadeFrom ) );
	msg.WriteLong( PackColor( fadeTo ) );
	msg.WriteLong( fadeStart );
	msg.WriteLong( fadeEnd );
*/

// [EN] Original FIXME: the light shader is not sent.
// [RU] FIXME оригинала: шейдер света не передаётся.
	// FIXME: send renderLight.shader
// [EN] Radius with a compressed float: 5 bits of exponent-ish range, 10 bits of fraction.
// [RU] Радиус в сжатом float: 5 бит диапазона, 10 бит дробной части.
	msg.WriteFloat( renderLight.lightRadius[0], 5, 10 );
	msg.WriteFloat( renderLight.lightRadius[1], 5, 10 );
	msg.WriteFloat( renderLight.lightRadius[2], 5, 10 );

// [EN] RGBA shader parms packed into one long.
// [RU] Параметры шейдера RGBA, упакованные в одно длинное целое.
	msg.WriteLong( PackColor( idVec4( renderLight.shaderParms[SHADERPARM_RED],
									  renderLight.shaderParms[SHADERPARM_GREEN],
									  renderLight.shaderParms[SHADERPARM_BLUE],
									  renderLight.shaderParms[SHADERPARM_ALPHA] ) ) );

// [EN] Time scale, time offset and mode.
// [RU] Масштаб времени, смещение времени и режим.
	msg.WriteFloat( renderLight.shaderParms[SHADERPARM_TIMESCALE], 5, 10 );
	msg.WriteLong( renderLight.shaderParms[SHADERPARM_TIMEOFFSET] );
// [EN] Disabled: diversity is not networked.
// [RU] Отключено: «разнообразие» не передаётся по сети.
	//msg.WriteByte( renderLight.shaderParms[SHADERPARM_DIVERSITY] );
	msg.WriteShort( renderLight.shaderParms[SHADERPARM_MODE] );

// [EN] Color of the flare model.
// [RU] Цвет модели-вспышки.
	WriteColorToSnapshot( msg );
}

// [EN] ReadFromSnapshot: deserializes the light from a network snapshot.
// [RU] ReadFromSnapshot: десериализует свет из сетевого снапшота.
/*
================
idLight::ReadFromSnapshot
================
*/
// [EN] ReadFromSnapshot: reads what WriteToSnapshot wrote and refreshes the renderer if anything changed.
// [RU] ReadFromSnapshot: читает то, что записал WriteToSnapshot, и обновляет рендерер при изменениях.
// @param msg [EN] received message / [RU] полученное сообщение
void idLight::ReadFromSnapshot( const idBitMsgDelta &msg ) {
// [EN] shaderColor: temporary unpacked RGBA.
// [RU] shaderColor: временный распакованный RGBA.
	idVec4	shaderColor;
// [EN] oldCurrentLevel: level before the update, to detect changes.
// [RU] oldCurrentLevel: уровень до обновления, чтобы заметить изменения.
	int		oldCurrentLevel = currentLevel;
// [EN] oldBaseColor: color before the update.
// [RU] oldBaseColor: цвет до обновления.
	idVec3	oldBaseColor = baseColor;

// [EN] Read physics and bind info.
// [RU] Прочитать физику и привязку.
	GetPhysics()->ReadFromSnapshot( msg );
	ReadBindFromSnapshot( msg );

// [EN] Read the new level.
// [RU] Прочитать новый уровень.
	currentLevel = msg.ReadByte();
// [EN] Level changed: run On/Off so flickering lights start/stop their sound.
// [RU] Уровень изменился: вызвать On/Off, чтобы мигающий свет запускал/останавливал звук.
	if ( currentLevel != oldCurrentLevel ) {
// [EN] Original comment: doing this directly rather than through events keeps flickering out of sync between clients, but avoids saving events that would happen globally in the world.
// [RU] Комментарий оригинала: прямой вызов, а не события, рассинхронизирует мигание между клиентами, зато не нужно сохранять события, которые происходили бы глобально в мире.
		// need to call On/Off for flickering lights to start/stop the sound
		// while doing it this way rather than through events, the flickering is out of sync between clients
		// but at least there is no question about saving the event and having them happening globally in the world
// [EN] Non-zero level: it is on.
// [RU] Ненулевой уровень: свет включён.
		if ( currentLevel ) {
			On();
// [EN] Zero level: it is off.
// [RU] Нулевой уровень: свет выключен.
		} else {
			Off();
		}
	}
// [EN] Unpack the base color.
// [RU] Распаковать базовый цвет.
	UnpackColor( msg.ReadLong(), baseColor );
// [EN] Disabled: parent entity number is not networked.
// [RU] Отключено: номер родительской сущности не передаётся по сети.
	// lightParentEntityNum = msg.ReadBits( GENTITYNUM_BITS );	

// [EN] Disabled block: fade data (matches WriteToSnapshot).
// [RU] Отключённый блок: данные перехода (совпадает с WriteToSnapshot).
/*	// only helps prediction
	UnpackColor( msg.ReadLong(), fadeFrom );
	UnpackColor( msg.ReadLong(), fadeTo );
	fadeStart = msg.ReadLong();
	fadeEnd = msg.ReadLong();
*/

// [EN] Original FIXME: the shader is not read.
// [RU] FIXME оригинала: шейдер не читается.
	// FIXME: read renderLight.shader
	renderLight.lightRadius[0] = msg.ReadFloat( 5, 10 );
	renderLight.lightRadius[1] = msg.ReadFloat( 5, 10 );
	renderLight.lightRadius[2] = msg.ReadFloat( 5, 10 );

// [EN] Unpack RGBA shader parms.
// [RU] Распаковать параметры шейдера RGBA.
	UnpackColor( msg.ReadLong(), shaderColor );
	renderLight.shaderParms[SHADERPARM_RED] = shaderColor[0];
	renderLight.shaderParms[SHADERPARM_GREEN] = shaderColor[1];
	renderLight.shaderParms[SHADERPARM_BLUE] = shaderColor[2];
	renderLight.shaderParms[SHADERPARM_ALPHA] = shaderColor[3];

// [EN] Time scale, time offset, mode.
// [RU] Масштаб времени, смещение времени, режим.
	renderLight.shaderParms[SHADERPARM_TIMESCALE] = msg.ReadFloat( 5, 10 );
	renderLight.shaderParms[SHADERPARM_TIMEOFFSET] = msg.ReadLong();
// [EN] Disabled: diversity.
// [RU] Отключено: «разнообразие».
	//renderLight.shaderParms[SHADERPARM_DIVERSITY] = msg.ReadFloat();
	renderLight.shaderParms[SHADERPARM_MODE] = msg.ReadShort();

// [EN] Flare model color.
// [RU] Цвет модели-вспышки.
	ReadColorFromSnapshot( msg );

// [EN] Only push to the renderer if something actually changed.
// [RU] Отправлять в рендерер, только если что-то действительно изменилось.
	if ( msg.HasChanged() ) {
// [EN] Level or color changed: recompute everything.
// [RU] Уровень или цвет изменился: пересчитать всё.
		if ( ( currentLevel != oldCurrentLevel ) || ( baseColor != oldBaseColor ) ) {
			SetLightLevel();
// [EN] Otherwise just refresh the existing definitions.
// [RU] Иначе просто обновить существующие определения.
		} else {
			PresentLightDefChange();
			PresentModelDefChange();
		}
	}
}

// [EN] ClientReceiveEvent: handles events sent by the server.
// [RU] ClientReceiveEvent: обрабатывает события, присланные сервером.
/*
================
idLight::ClientReceiveEvent
================
*/
// [EN] ClientReceiveEvent: on EVENT_BECOMEBROKEN the client breaks the light too, everything else goes to the base entity.
// [RU] ClientReceiveEvent: на EVENT_BECOMEBROKEN клиент тоже разбивает свет, всё остальное передаётся базовой сущности.
// @param event [EN] event id / [RU] id события
// @param time [EN] game time of the event / [RU] игровое время события
// @param msg [EN] event payload / [RU] данные события
// @return [EN] true if handled / [RU] true, если обработано
bool idLight::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {

	switch( event ) {
// [EN] The server told us the light was destroyed.
// [RU] Сервер сообщил, что свет уничтожен.
		case EVENT_BECOMEBROKEN: {
// [EN] No activator on the client side.
// [RU] На клиенте активатора нет.
			BecomeBroken( NULL );
			return true;
		}
// [EN] Unknown event: let idEntity handle it.
// [RU] Неизвестное событие: пусть обрабатывает idEntity.
		default: {
			return idEntity::ClientReceiveEvent( event, time, msg );
		}
	}
// [EN] Unreachable for known events, false for unknown ones.
// [RU] Недостижимо для известных событий, false для неизвестных.
	return false;
}
