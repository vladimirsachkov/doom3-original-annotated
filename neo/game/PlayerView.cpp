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

	[EN] File overview (PlayerView.cpp): implements idPlayerView, the owner of
	     first-person screen effects for a player. Each frame the player calls
	     RenderPlayerView(), which picks a drawing mode (normal, influence,
	     damage double vision, berserk) and then draws fades, overlay blobs
	     (damage marks), HUD, armor pulse, tunnel vision for low health, BFG
	     vision and the multiplayer lagometer. Damage impulses and weapon
	     recoil add short-lived camera kicks evaluated by AngleOffset(), and
	     sound loudness drives view shake via CalculateShake()/ShakeAxis().
	     Terms: blob = semi-transparent 2D picture stretched over the screen;
	     material = idMaterial shader/texture owned by declManager (never freed
	     here); cvar = console variable (g_doubleVision, g_dvTime, g_kickTime,
	     g_kickAmplitude, g_blobTime, g_blobSize, g_skipViewEffects, ...);
	     HUD = idUserInterface drawn over the scene; renderView_t = view
	     description (origin, axis, FOV, time) for a frame; gameLocal.time =
	     game time in milliseconds; gameLocal.realClientTime = client real time
	     in milliseconds used for fades; render target / CropRenderSize =
	     drawing into a texture instead of the screen; BERSERK and powerups =
	     timed inventory effects.

	[RU] Обзор файла (PlayerView.cpp): реализует idPlayerView — владельца
	     экранных эффектов вида от первого лица для игрока. Каждый кадр игрок
	     вызывает RenderPlayerView(), который выбирает режим отрисовки (обычный,
	     влияние, двойное зрение от урона, берсерк), а затем рисует затемнения,
	     накладки-blob (следы урона), HUD, пульс брони, туннельное зрение при
	     низком здоровье, видение BFG и лагометр мультиплеера. Импульсы урона и
	     отдача оружия добавляют короткие толчки камеры, вычисляемые в
	     AngleOffset(), а громкость звука задаёт тряску вида через
	     CalculateShake()/ShakeAxis().
	     Термины: blob — полупрозрачная 2D-картинка, растянутая на экран;
	     материал (material) — шейдер/текстура idMaterial, принадлежит
	     declManager (здесь не освобождается); cvar — консольная переменная
	     (g_doubleVision, g_dvTime, g_kickTime, g_kickAmplitude, g_blobTime,
	     g_blobSize, g_skipViewEffects, ...); HUD — idUserInterface поверх сцены;
	     renderView_t — описание вида (позиция, ось, FOV, время) на кадр;
	     gameLocal.time — игровое время в миллисекундах; gameLocal.realClientTime —
	     реальное клиентское время в миллисекундах для затемнений; рендер в
	     текстуру / CropRenderSize — отрисовка в текстуру вместо экрана; BERSERK
	     и бонусы (powerups) — временные эффекты инвентаря.

===============================================================================
*/
// [EN] IMPULSE_DELAY: minimum interval in milliseconds between two accepted DamageImpulse() calls. A second hit inside this window is ignored ("keep shotgun from obliterating the view").
// [RU] IMPULSE_DELAY: минимальный интервал в миллисекундах между двумя принятыми вызовами DamageImpulse(). Второй удар внутри этого окна игнорируется («чтобы дробовик не забивал вид»).
const int IMPULSE_DELAY = 150;
/*
==============
idPlayerView::idPlayerView
==============
*/
/*
==============
[EN] idPlayerView: constructor. Clears screen blob slots and the stored view, sets player = NULL, resolves every effect material through declManager (only the lagometer material is looked up non-fatally), resets all timers/colors and calls ClearEffects() so no effect is active on a fresh player.
[RU] idPlayerView: конструктор. Очищает слоты накладок и сохранённый view, задаёт player = NULL, находит все материалы эффектов через declManager (только материал лагометра ищется без фатальной ошибки), сбрасывает таймеры/цвета и вызывает ClearEffects(), чтобы у нового игрока не было активных эффектов.
==============
*/
idPlayerView::idPlayerView() {
	// [EN] screenBlobs: all MAX_SCREEN_BLOBS overlay slots zeroed (no material, finishTime 0 = expired).
	// [RU] screenBlobs: все MAX_SCREEN_BLOBS слотов накладок обнулены (материала нет, finishTime 0 = истекли).
	memset( screenBlobs, 0, sizeof( screenBlobs ) );
	// [EN] view: stored renderView_t zeroed; it is only serialized in savegames (drawing methods use player->GetRenderView()).
	// [RU] view: сохранённый renderView_t обнулён; он только пишется в сохранения (методы отрисовки берут player->GetRenderView()).
	memset( &view, 0, sizeof( view ) );
	// [EN] player: owning idPlayer pointer; SetPlayerEntity() assigns it before the view is rendered.
	// [RU] player: указатель на игрока-владельца idPlayer; SetPlayerEntity() задаёт его до отрисовки вида.
	player = NULL;
	// [EN] Material lookups (all owned by declManager): dvMaterial = "_scratch" render target image for double vision/berserk;
	//      tunnelMaterial = low-health tunnel vision overlay; armorMaterial = armor damage pulse; berserkMaterial = berserk overlay;
	//      irGogglesMaterial = IR goggles blend (initialized/saved only, not drawn here); bloodSprayMaterial = blood spray (AddBloodSpray body is commented out);
	//      bfgMaterial = BFG vision overlay; lagoMaterial = optional lagometer icon (false = missing material must not raise an error, may be NULL).
	// [RU] Поиск материалов (все принадлежат declManager): dvMaterial = изображение цели "_scratch" для двойного зрения/берсерка;
	//      tunnelMaterial = оверлей туннельного зрения при низком здоровье; armorMaterial = пульс урона по броне; berserkMaterial = оверлей берсерка;
	//      irGogglesMaterial = смесь ИК-очков (только инициализируется/сохраняется, здесь не рисуется); bloodSprayMaterial = брызги крови (тело AddBloodSpray закомментировано);
	//      bfgMaterial = оверлей видения BFG; lagoMaterial = необязательная иконка лагометра (false = отсутствие материала не должно быть ошибкой, может быть NULL).
	dvMaterial = declManager->FindMaterial( "_scratch" );
	tunnelMaterial = declManager->FindMaterial( "textures/decals/tunnel" );
	armorMaterial = declManager->FindMaterial( "armorViewEffect" );
	berserkMaterial = declManager->FindMaterial( "textures/decals/berserk" );
	irGogglesMaterial = declManager->FindMaterial( "textures/decals/irblend" );
	bloodSprayMaterial = declManager->FindMaterial( "textures/decals/bloodspray" );
	bfgMaterial = declManager->FindMaterial( "textures/decals/bfgvision" );
	lagoMaterial = declManager->FindMaterial( LAGO_MATERIAL, false );
	// [EN] Initial effect state: bfgVision off; dvFinishTime/kickFinishTime = 0 (in the past -> no double vision / kick); kickAngles zero;
	//      lastDamageTime = 0.0f seconds; fadeTime = 0 (no fade), fadeRate = 0; fadeFrom/fadeTo/fadeColor = transparent black;
	//      shakeAng = zero angles (no shake).
	// [RU] Начальное состояние эффектов: bfgVision выключен; dvFinishTime/kickFinishTime = 0 (в прошлом -> нет двойного зрения/толчка); kickAngles нулевые;
	//      lastDamageTime = 0.0f секунд; fadeTime = 0 (затемнения нет), fadeRate = 0; fadeFrom/fadeTo/fadeColor = прозрачный чёрный;
	//      shakeAng = нулевые углы (тряски нет).
	bfgVision = false;
	dvFinishTime = 0;
	kickFinishTime = 0;
	kickAngles.Zero();
	lastDamageTime = 0.0f;
	fadeTime = 0;
	fadeRate = 0.0;
	fadeFromColor.Zero();
	fadeToColor.Zero();
	fadeColor.Zero();
	shakeAng.Zero();

	// [EN] ClearEffects() pushes all timers into the past and disables blobs/fade/BFG vision.
	// [RU] ClearEffects() уводит все таймеры в прошлое и отключает накладки/затемнение/видение BFG.
	ClearEffects();
}

/*
==============
idPlayerView::Save
==============
*/
/*
==============
[EN] idPlayerView::Save: serializes every active view effect into a savegame: all 8 screen blobs (material reference and x/y/w/h, texture coords s1/t1/s2/t2, times, drift), double-vision timer and material, kick timer/angles, bfgVision, all effect materials by reference, lastDamageTime, the fade colors/rate/time, shakeAng, the owning player reference and the stored render view.
     @param savefile [EN] savegame writer provided by the engine.
                     [RU] объект записи сохранения, переданный движком.
[RU] idPlayerView::Save: сохраняет все активные эффекты вида в файл сохранения: все 8 накладок (ссылку на материал и x/y/w/h, текстурные координаты s1/t1/s2/t2, времена, снос), таймер и материал двойного зрения, таймер/углы толчка, bfgVision, все материалы эффектов по ссылке, lastDamageTime, цвета/скорость/время затемнения, shakeAng, ссылку на игрока-владельца и сохранённый render view.
==============
*/
void idPlayerView::Save( idSaveGame *savefile ) const {
	// [EN] i: loop counter over blob slots; blob: pointer walking from screenBlobs[0] through MAX_SCREEN_BLOBS entries.
	// [RU] i: счётчик цикла по слотам накладок; blob: указатель, проходящий от screenBlobs[0] по MAX_SCREEN_BLOBS элементам.
	int i;
	const screenBlob_t *blob;

	blob = &screenBlobs[ 0 ];
	// [EN] Each blob is written field by field; materials are stored as references/names and resolved again by ReadMaterial() on load.
	// [RU] Каждая накладка пишется по полям; материалы сохраняются как ссылки/имена и заново находятся через ReadMaterial() при загрузке.
	for( i = 0; i < MAX_SCREEN_BLOBS; i++, blob++ ) {
		savefile->WriteMaterial( blob->material );
		savefile->WriteFloat( blob->x );
		savefile->WriteFloat( blob->y );
		savefile->WriteFloat( blob->w );
		savefile->WriteFloat( blob->h );
		savefile->WriteFloat( blob->s1 );
		savefile->WriteFloat( blob->t1 );
		savefile->WriteFloat( blob->s2 );
		savefile->WriteFloat( blob->t2 );
		savefile->WriteInt( blob->finishTime );
		savefile->WriteInt( blob->startFadeTime );
		savefile->WriteFloat( blob->driftAmount );
	}

	savefile->WriteInt( dvFinishTime );
	savefile->WriteMaterial( dvMaterial );
	savefile->WriteInt( kickFinishTime );
	savefile->WriteAngles( kickAngles );
	savefile->WriteBool( bfgVision );

	savefile->WriteMaterial( tunnelMaterial );
	savefile->WriteMaterial( armorMaterial );
	savefile->WriteMaterial( berserkMaterial );
	savefile->WriteMaterial( irGogglesMaterial );
	savefile->WriteMaterial( bloodSprayMaterial );
	savefile->WriteMaterial( bfgMaterial );
	savefile->WriteFloat( lastDamageTime );

	savefile->WriteVec4( fadeColor );
	savefile->WriteVec4( fadeToColor );
	savefile->WriteVec4( fadeFromColor );
	savefile->WriteFloat( fadeRate );
	savefile->WriteInt( fadeTime );

	savefile->WriteAngles( shakeAng );

	savefile->WriteObject( player );
	savefile->WriteRenderView( view );
}

/*
==============
idPlayerView::Restore
==============
*/
/*
==============
[EN] idPlayerView::Restore: reverses Save(): reads back all blobs, timers, materials, fade state, shake angles, the player entity reference and the stored render view from the savegame. Materials are re-resolved by name via ReadMaterial().
     @param savefile [EN] savegame reader provided by the engine.
                     [RU] объект чтения сохранения, переданный движком.
[RU] idPlayerView::Restore: обратная операция к Save(): читает из сохранения все накладки, таймеры, материалы, состояние затемнения, углы тряски, ссылку на сущность игрока и сохранённый render view. Материалы заново находятся по имени через ReadMaterial().
==============
*/
void idPlayerView::Restore( idRestoreGame *savefile ) {
	// [EN] i: loop counter over blob slots; blob: pointer walking through screenBlobs.
	// [RU] i: счётчик цикла по слотам накладок; blob: указатель, проходящий по screenBlobs.
	int i;
	screenBlob_t *blob;

	blob = &screenBlobs[ 0 ];
	for( i = 0; i < MAX_SCREEN_BLOBS; i++, blob++ ) {
		savefile->ReadMaterial( blob->material );
		savefile->ReadFloat( blob->x );
		savefile->ReadFloat( blob->y );
		savefile->ReadFloat( blob->w );
		savefile->ReadFloat( blob->h );
		savefile->ReadFloat( blob->s1 );
		savefile->ReadFloat( blob->t1 );
		savefile->ReadFloat( blob->s2 );
		savefile->ReadFloat( blob->t2 );
		savefile->ReadInt( blob->finishTime );
		savefile->ReadInt( blob->startFadeTime );
		savefile->ReadFloat( blob->driftAmount );
	}

	savefile->ReadInt( dvFinishTime );
	savefile->ReadMaterial( dvMaterial );
	savefile->ReadInt( kickFinishTime );
	savefile->ReadAngles( kickAngles );			
	savefile->ReadBool( bfgVision );

	savefile->ReadMaterial( tunnelMaterial );
	savefile->ReadMaterial( armorMaterial );
	savefile->ReadMaterial( berserkMaterial );
	savefile->ReadMaterial( irGogglesMaterial );
	savefile->ReadMaterial( bloodSprayMaterial );
	savefile->ReadMaterial( bfgMaterial );
	savefile->ReadFloat( lastDamageTime );

	savefile->ReadVec4( fadeColor );
	savefile->ReadVec4( fadeToColor );
	savefile->ReadVec4( fadeFromColor );
	savefile->ReadFloat( fadeRate );
	savefile->ReadInt( fadeTime );

	savefile->ReadAngles( shakeAng );

	// [EN] reinterpret_cast lets ReadObject restore the typed idPlayer pointer through a reference to the base idClass.
	// [RU] reinterpret_cast позволяет ReadObject восстановить типизированный указатель idPlayer через ссылку на базовый idClass.
	savefile->ReadObject( reinterpret_cast<idClass *&>( player ) );
	savefile->ReadRenderView( view );
}

/*
==============
idPlayerView::SetPlayerEntity
==============
*/
/*
==============
[EN] idPlayerView::SetPlayerEntity: binds this view controller to its owning player entity (stored in player). Called when the player object is created or restored; many draw methods dereference player, so it must be set before RenderPlayerView().
     @param playerEnt [EN] owning player entity (may be NULL to unbind).
                      [RU] сущность игрока-владельца (может быть NULL для отвязки).
[RU] idPlayerView::SetPlayerEntity: привязывает контроллер вида к сущности игрока-владельца (сохраняется в player). Вызывается при создании/восстановлении игрока; многие методы отрисовки разыменовывают player, поэтому указатель должен быть задан до RenderPlayerView().
==============
*/
void idPlayerView::SetPlayerEntity( idPlayer *playerEnt ) {
	player = playerEnt;
}

/*
==============
idPlayerView::ClearEffects
==============
*/
/*
==============
[EN] idPlayerView::ClearEffects: cancels all transient screen effects (used on respawn/load/new player). Offsets the damage and kick timers 99999 ms into the past, expires every blob at the current time, cancels fades and turns off BFG vision.
[RU] idPlayerView::ClearEffects: отменяет все временные экранные эффекты (при респавне/загрузке/новом игроке). Уводит таймеры урона и толчка на 99999 мс в прошлое, завершает все накладки текущим временем, отменяет затемнения и выключает видение BFG.
==============
*/
void idPlayerView::ClearEffects() {
	// [EN] lastDamageTime: stored in seconds (MS2SEC); subtracting 99999 ms puts it in the past so the impulse guard and tunnel-vision red tint are inactive. dvFinishTime/kickFinishTime are timestamps in ms, also moved 99999 ms back (may be negative early in the game).
	// [RU] lastDamageTime: хранится в секундах (MS2SEC); вычитание 99999 мс уводит время в прошлое, отключая защиту от повторных импульсов и красный оттенок туннельного зрения. dvFinishTime/kickFinishTime — метки в мс, тоже сдвинуты на 99999 мс назад (в начале игры могут быть отрицательными).
	lastDamageTime = MS2SEC( gameLocal.time - 99999 );

	dvFinishTime = ( gameLocal.time - 99999 );
	kickFinishTime = ( gameLocal.time - 99999 );

	// [EN] Expire every blob slot now (finishTime = gameLocal.time).
	// [RU] Завершаем все слоты накладок сейчас (finishTime = gameLocal.time).
	for ( int i = 0 ; i < MAX_SCREEN_BLOBS ; i++ ) {
		screenBlobs[i].finishTime = gameLocal.time;
	}

	// [EN] fadeTime = 0 disables ScreenFade(); bfgVision = false removes the BFG overlay.
	// [RU] fadeTime = 0 отключает ScreenFade(); bfgVision = false убирает оверлей BFG.
	fadeTime = 0;
	bfgVision = false;
}

/*
==============
idPlayerView::GetScreenBlob
==============
*/
/*
==============
[EN] idPlayerView::GetScreenBlob: picks a reusable overlay slot — the screenBlobs entry with the smallest finishTime (earliest expiring, i.e. the oldest effect). If all slots are still active this overwrites the oldest active blob.
     @return [EN] pointer to the chosen screenBlobs slot (never NULL; owned by this object).
             [RU] указатель на выбранный слот screenBlobs (никогда не NULL; принадлежит этому объекту).
[RU] idPlayerView::GetScreenBlob: выбирает переиспользуемый слот накладки — элемент screenBlobs с наименьшим finishTime (раньше всех истекающий, т.е. самый старый эффект). Если все слоты ещё активны, перезаписывается самый старый из активных.
==============
*/
screenBlob_t *idPlayerView::GetScreenBlob() {
	// [EN] oldest: current best candidate slot, initialised to slot 0 and replaced whenever a slot expires earlier.
	// [RU] oldest: текущий лучший кандидат, начинается со слота 0 и заменяется, если найден слот с более ранним finishTime.
	screenBlob_t	*oldest = &screenBlobs[0];

	for ( int i = 1 ; i < MAX_SCREEN_BLOBS ; i++ ) {
		if ( screenBlobs[i].finishTime < oldest->finishTime ) {
			oldest = &screenBlobs[i];
		}
	}
	return oldest;
}

/*
==============
idPlayerView::DamageImpulse

LocalKickDir is the direction of force in the player's coordinate system,
which will determine the head kick direction
==============
*/
/*
==============
[EN] idPlayerView::DamageImpulse: applies the visual feedback of a hit described by damageDef. Ignored if the previous accepted impulse was less than IMPULSE_DELAY (150 ms) ago. Otherwise it (1) extends double vision by g_dvTime * "dv_time" ms, capped at now + 5000 ms; (2) sets the head-kick finish time and kickAngles from "kick_time", "kick_amplitude" and localKickDir; (3) spawns a screen blob from "blob_time", "mtr_blob", "blob_x/y/width/height"; (4) records lastDamageTime = now in seconds.
     LocalKickDir (translation of the original note): direction of the force in the player's local coordinate system, which determines the head kick direction.
     @param localKickDir [EN] hit direction in player-local space: x = forward/back, y = side, z = up/down. x and z pitch the view, y yaws (half strength) and rolls it.
                         [RU] направление удара в локальной системе игрока: x — вперёд/назад, y — вбок, z — вверх/вниз. x и z наклоняют вид (тангаж), y поворачивает (вполсилы) и даёт крен.
     @param damageDef [EN] damage definition dictionary (entity spawnargs with dv_time, kick_time, kick_amplitude, blob_* keys); must not be NULL.
                       [RU] словарь описания урона (spawnargs сущности с ключами dv_time, kick_time, kick_amplitude, blob_*); не должен быть NULL.
[RU] idPlayerView::DamageImpulse: применяет визуальную реакцию на удар, описанный damageDef. Игнорируется, если с прошлого принятого импульса прошло меньше IMPULSE_DELAY (150 мс). Иначе: (1) продлевает двойное зрение на g_dvTime * "dv_time" мс (не дальше now + 5000 мс); (2) задаёт время окончания и углы толчка головы из "kick_time", "kick_amplitude" и localKickDir; (3) создаёт накладку из "blob_time", "mtr_blob", "blob_x/y/width/height"; (4) записывает lastDamageTime = сейчас в секундах.
     Перевод исходного комментария про LocalKickDir: направление силы в локальной системе координат игрока, определяющее направление толчка головы.
==============
*/
void idPlayerView::DamageImpulse( idVec3 localKickDir, const idDict *damageDef ) {
	//
	// double vision effect
	//
	// [EN] Original note above: keep shotgun (multi-pellet) hits from obliterating the view. lastDamageTime is in seconds, so it is converted back with SEC2MS before adding IMPULSE_DELAY.
	// [RU] Перевод исходного комментария выше: не даём дробовику (много дробинок) «забить» вид. lastDamageTime хранится в секундах, поэтому перед прибавлением IMPULSE_DELAY переводится обратно через SEC2MS.
	if ( lastDamageTime > 0.0f && SEC2MS( lastDamageTime ) + IMPULSE_DELAY > gameLocal.time ) {
		// keep shotgun from obliterating the view
		return;
	}

	// [EN] dvTime: double-vision strength/duration value from damageDef "dv_time"; 0 disables the double-vision part. Original code adds g_dvTime * dvTime directly to the millisecond finish timestamp.
	// [RU] dvTime: значение силы/длительности двойного зрения из damageDef "dv_time"; 0 отключает эту часть. В оригинале g_dvTime * dvTime прибавляется прямо к миллисекундной метке окончания.
	float	dvTime = damageDef->GetFloat( "dv_time" );
	if ( dvTime ) {
		// [EN] If previous double vision already expired, restart from now; then add the new duration; cap at now + 5000 ms so god-mode hits do not accumulate endlessly (original note above).
		// [RU] Если прошлое двойное зрение уже истекло, начинаем от текущего времени; затем прибавляем длительность; ограничение now + 5000 мс, чтобы в god mode эффект не накапливался бесконечно (перевод исходного комментария выше).
		if ( dvFinishTime < gameLocal.time ) {
			dvFinishTime = gameLocal.time;
		}
		dvFinishTime += g_dvTime.GetFloat() * dvTime;
		// don't let it add up too much in god mode
		if ( dvFinishTime > gameLocal.time + 5000 ) {
			dvFinishTime = gameLocal.time + 5000;
		}
	}

	//
	// head angle kick
	//
	// [EN] kickTime: kick duration value from damageDef "kick_time"; 0 disables the head-kick part. kickFinishTime is now + g_kickTime * kickTime in milliseconds.
	// [RU] kickTime: значение длительности толчка из damageDef "kick_time"; 0 отключает толчок. kickFinishTime = now + g_kickTime * kickTime в миллисекундах.
	float	kickTime = damageDef->GetFloat( "kick_time" );
	if ( kickTime ) {
		// [EN] g_kickTime: cvar scaling all kick/recoil durations (1.0 = normal); the resulting kick finishes at this game time.
		// [RU] g_kickTime: cvar-множитель длительности толчков/отдачи (1.0 = обычно); толчок завершится в это игровое время.
		kickFinishTime = gameLocal.time + g_kickTime.GetFloat() * kickTime;

		// forward / back kick will pitch view
		// [EN] Mapping localKickDir to kickAngles (idAngles: [0]=pitch, [1]=yaw, [2]=roll, degrees):
		//      forward/back and up/down both pitch the view; side gives half-strength yaw and full roll. Translation of the original inline notes below.
		// [RU] Соответствие localKickDir и kickAngles (idAngles: [0]=тангаж, [1]=рыскание, [2]=крен, градусы):
		//      вперёд/назад и вверх/вниз оба дают тангаж; бок даёт вполсилы рыскание и полный крен. Перевод исходных комментариев ниже.
		kickAngles[0] = localKickDir[0];

		// side kick will yaw view
		kickAngles[1] = localKickDir[1]*0.5f;

		// up / down kick will pitch view
		kickAngles[0] += localKickDir[2];

		// roll will come from  side
		kickAngles[2] = localKickDir[1];

		// [EN] kickAmplitude: multiplier from damageDef "kick_amplitude"; when non-zero it scales all three kick angles at once.
		// [RU] kickAmplitude: множитель из damageDef "kick_amplitude"; если не ноль, умножает все три угла толчка сразу.
		float kickAmplitude = damageDef->GetFloat( "kick_amplitude" );
		if ( kickAmplitude ) {
			kickAngles *= kickAmplitude;
		}
	}

	//
	// screen blob
	//
	// [EN] blobTime: overlay lifetime value from damageDef "blob_time"; 0 disables the blob. Original code multiplies it directly as milliseconds by cvar g_blobTime.
	// [RU] blobTime: значение времени жизни накладки из damageDef "blob_time"; 0 отключает накладку. В оригинале умножается напрямую как миллисекунды на cvar g_blobTime.
	float	blobTime = damageDef->GetFloat( "blob_time" );
	if ( blobTime ) {
		// [EN] blob: borrowed pointer to the reused oldest screen blob slot; its fields are overwritten below.
		// [RU] blob: заимствованный указатель на переиспользуемый старейший слот накладки; поля перезаписываются ниже.
		screenBlob_t	*blob = GetScreenBlob();
		blob->startFadeTime = gameLocal.time;
		blob->finishTime = gameLocal.time + blobTime * g_blobTime.GetFloat();

		// [EN] materialName: spawnarg "mtr_blob" with the material path for the overlay; FindMaterial returns a declManager-owned pointer (or default/error material if missing).
		// [RU] materialName: spawnarg "mtr_blob" с путём материала накладки; FindMaterial возвращает указатель из declManager (или материал по умолчанию/ошибки, если не найден).
		const char *materialName = damageDef->GetString( "mtr_blob" );
		blob->material = declManager->FindMaterial( materialName );
		blob->x = damageDef->GetFloat( "blob_x" );
		// [EN] Random jitter for x and y: (RandomInt() & 63) - 32 gives -32..+31 pixels in HUD coordinates.
		// [RU] Случайный разброс x и y: (RandomInt() & 63) - 32 даёт от -32 до +31 пикселя в координатах HUD.
		blob->x += ( gameLocal.random.RandomInt()&63 ) - 32;
		blob->y = damageDef->GetFloat( "blob_y" );
		blob->y += ( gameLocal.random.RandomInt()&63 ) - 32;
		
		// [EN] scale: random size multiplier (224..287)/256 ≈ 0.875..1.121, so each blob gets a slightly different size; w/h are scaled by g_blobSize cvar too.
		// [RU] scale: случайный множитель размера (224..287)/256 ≈ 0.875..1.121, чтобы накладки чуть отличались по размеру; w/h также умножаются на cvar g_blobSize.
		float scale = ( 256 + ( ( gameLocal.random.RandomInt()&63 ) - 32 ) ) / 256.0f;
		blob->w = damageDef->GetFloat( "blob_width" ) * g_blobSize.GetFloat() * scale;
		blob->h = damageDef->GetFloat( "blob_height" ) * g_blobSize.GetFloat() * scale;
		// [EN] Texture coordinates: full 0..1 rectangle (s1,t1 top-left, s2,t2 bottom-right), not mirrored.
		// [RU] Текстурные координаты: полный прямоугольник 0..1 (s1,t1 левый верх, s2,t2 правый низ), без зеркалирования.
		blob->s1 = 0;
		blob->t1 = 0;
		blob->s2 = 1;
		blob->t2 = 1;
	}

	//
	// save lastDamageTime for tunnel vision accentuation
	//
	// [EN] Record the accepted impulse time in seconds (MS2SEC) for the IMPULSE_DELAY guard and for tunnel-vision red tinting (original note above).
	// [RU] Запоминаем время принятого импульса в секундах (MS2SEC) для проверки IMPULSE_DELAY и красного оттенка туннельного зрения (перевод исходного комментария выше).
	lastDamageTime = MS2SEC( gameLocal.time );

}

/*
==================
idPlayerView::AddBloodSpray

If we need a more generic way to add blobs then we can do that
but having it localized here lets the material be pre-looked up etc.
==================
*/
/*
==================
[EN] idPlayerView::AddBloodSpray: intended to add a blood-spray screen blob of duration seconds (the original note above explains that the blob material was pre-looked up here for convenience). Original-code quirk: the entire implementation body is already commented out with an existing C block comment, so in this source the method does nothing and dead code inside (blob, scale, s1..t2) is not compiled.
     @param duration [EN] intended lifetime in seconds; unused because the body is commented out.
                     [RU] задуманное время жизни в секундах; не используется, так как тело закомментировано.
[RU] idPlayerView::AddBloodSpray: задумывался для добавления накладки брызг крови длительностью duration секунд (исходный комментарий выше поясняет, что материал накладки специально искался здесь заранее). Особенность оригинала: всё тело метода уже закомментировано существующим C-комментарием, поэтому в этом исходнике метод ничего не делает, а мёртвый код внутри (blob, scale, s1..t2) не компилируется.
==================
*/
void idPlayerView::AddBloodSpray( float duration ) {
/*
	if ( duration <= 0 || bloodSprayMaterial == NULL || g_skipViewEffects.GetBool() ) {
		return;
	}
	// visit this for chainsaw
	screenBlob_t *blob = GetScreenBlob();
	blob->startFadeTime = gameLocal.time;
	blob->finishTime = gameLocal.time + ( duration * 1000 );
	blob->material = bloodSprayMaterial;
	blob->x = ( gameLocal.random.RandomInt() & 63 ) - 32;
	blob->y = ( gameLocal.random.RandomInt() & 63 ) - 32;
	blob->driftAmount = 0.5f + gameLocal.random.CRandomFloat() * 0.5;
	float scale = ( 256 + ( ( gameLocal.random.RandomInt()&63 ) - 32 ) ) / 256.0f;
	blob->w = 600 * g_blobSize.GetFloat() * scale;
	blob->h = 480 * g_blobSize.GetFloat() * scale;
	float s1 = 0.0f;
	float t1 = 0.0f;
	float s2 = 1.0f;
	float t2 = 1.0f;
	if ( blob->driftAmount < 0.6 ) {
		s1 = 1.0f;
		s2 = 0.0f;
	} else if ( blob->driftAmount < 0.75 ) {
		t1 = 1.0f;
		t2 = 0.0f;
	} else if ( blob->driftAmount < 0.85 ) {
		s1 = 1.0f;
		s2 = 0.0f;
		t1 = 1.0f;
		t2 = 0.0f;
	}
	blob->s1 = s1;
	blob->t1 = t1;
	blob->s2 = s2;
	blob->t2 = t2;
*/
}

/*
==================
idPlayerView::WeaponFireFeedback

Called when a weapon fires, generates head twitches, etc
==================
*/
/*
==================
[EN] idPlayerView::WeaponFireFeedback: called when a weapon fires (translation of the original note above) to add a short recoil kick. Reads integer "recoilTime" from the weapon def; if non-zero and no kick is currently active (kickFinishTime < gameLocal.time), copies "recoilAngles" (default "5 0 0" degrees) into kickAngles and sets kickFinishTime = now + g_kickTime * recoilTime. An active kick is never shortened ("don't shorten a damage kick in progress").
     @param weaponDef [EN] weapon definition dictionary with recoilTime/recoilAngles keys; must not be NULL.
                       [RU] словарь описания оружия с ключами recoilTime/recoilAngles; не должен быть NULL.
[RU] idPlayerView::WeaponFireFeedback: вызывается при выстреле (перевод исходного комментария выше) и добавляет короткий толчок отдачи. Читает целое "recoilTime" из описания оружия; если оно не ноль и сейчас нет активного толчка (kickFinishTime < gameLocal.time), копирует "recoilAngles" (по умолчанию "5 0 0" градусов) в kickAngles и ставит kickFinishTime = now + g_kickTime * recoilTime. Активный толчок никогда не укорачивается («не укорачивать ударный толчок, который уже идёт»).
==================
*/
void idPlayerView::WeaponFireFeedback( const idDict *weaponDef ) {
	// [EN] recoilTime: value of the weapon's "recoilTime" spawnarg (integer; used in ms-scaled math with g_kickTime); 0 means no recoil feedback.
	// [RU] recoilTime: значение spawnarg оружия "recoilTime" (целое; используется в миллисекундной формуле с g_kickTime); 0 — отдачи нет.
	int		recoilTime;

	recoilTime = weaponDef->GetInt( "recoilTime" );
	// don't shorten a damage kick in progress
	if ( recoilTime && kickFinishTime < gameLocal.time ) {
		// [EN] angles: temporary idAngles loaded from "recoilAngles" (pitch, yaw, roll in degrees), copied into kickAngles.
		// [RU] angles: временные idAngles из "recoilAngles" (тангаж, рыскание, крен в градусах), копируются в kickAngles.
		idAngles angles;
		weaponDef->GetAngles( "recoilAngles", "5 0 0", angles );
		kickAngles = angles;
		// [EN] finish: game time in ms when the recoil kick ends (g_kickTime scales it like damage kicks).
		// [RU] finish: игровое время в мс, когда закончится толчок отдачи (g_kickTime масштабирует его так же, как ударные толчки).
		int	finish = gameLocal.time + g_kickTime.GetFloat() * recoilTime;
		kickFinishTime = finish;
	}	

}

/*
===================
idPlayerView::CalculateShake
===================
*/
/*
===================
[EN] idPlayerView::CalculateShake: updates the random view shake angles from sound. Asks the sound world for the summed shake amplitude of all audible shake sounds at the player's eye position (gameLocal.time); the amplitude can exceed 1.0 because it sums every audible shake sound. Then sets shakeAng[0..2] (pitch, yaw, roll in degrees) to CRandomFloat() * shakeVolume, where CRandomFloat() is in [-1, 1].
[RU] idPlayerView::CalculateShake: обновляет случайные углы тряски вида по звуку. Запрашивает у звукового мира суммарную амплитуду тряски всех слышимых звуков в позиции глаз игрока (gameLocal.time); амплитуда может превышать 1.0, так как суммирует все слышимые звуки тряски. Затем задаёт shakeAng[0..2] (тангаж, рыскание, крен в градусах) как CRandomFloat() * shakeVolume, где CRandomFloat() в [-1, 1].
===================
*/
void idPlayerView::CalculateShake() {
	// [EN] origin, matrix: declared but never used in the original function (leftover locals; code untouched).
	// [RU] origin, matrix: объявлены, но нигде в оригинальной функции не используются (оставшиеся локальные переменные; код не тронут).
	idVec3	origin, matrix;

	// [EN] shakeVolume: summed shake amplitude at the player's first-person eye position at gameLocal.time. Translation of the original note below: it is nominally 0.0..1.0, but since all audible shake sounds are summed it can go over 1.0; ideally it would be mapped into an angle here.
	// [RU] shakeVolume: суммарная амплитуда тряски в позиции глаз игрока от первого лица на gameLocal.time. Перевод исходного комментария ниже: номинально 0.0..1.0, но из-за суммирования всех слышимых звуков может превышать 1.0; ideally её следовало бы здесь преобразовать в угол.
	float shakeVolume = gameSoundWorld->CurrentShakeAmplitudeForPosition( gameLocal.time, player->firstPersonViewOrigin );
	//
	// shakeVolume should somehow be molded into an angle here
	// it should be thought of as being in the range 0.0 -> 1.0, although
	// since CurrentShakeAmplitudeForPosition() returns all the shake sounds
	// the player can hear, it can go over 1.0 too.
	//
	// [EN] shakeAng[0..2]: random shake angles (pitch, yaw, roll, degrees) proportional to shakeVolume; CRandomFloat() returns a value in [-1, 1].
	// [RU] shakeAng[0..2]: случайные углы тряски (тангаж, рыскание, крен, градусы), пропорциональные shakeVolume; CRandomFloat() возвращает значение из [-1, 1].
	shakeAng[0] = gameLocal.random.CRandomFloat() * shakeVolume;
	shakeAng[1] = gameLocal.random.CRandomFloat() * shakeVolume;
	shakeAng[2] = gameLocal.random.CRandomFloat() * shakeVolume;
}

/*
===================
idPlayerView::ShakeAxis
===================
*/
/*
===================
[EN] idPlayerView::ShakeAxis: converts the current shakeAng (degrees) into a 3x3 rotation matrix that SingleView() multiplies into the view axis.
     @return [EN] rotation matrix representing the current sound-driven view shake.
             [RU] матрица поворота, задающая текущую тряску вида от звука.
[RU] idPlayerView::ShakeAxis: превращает текущие shakeAng (градусы) в матрицу поворота 3x3, которую SingleView() умножает в ось вида.
===================
*/
idMat3 idPlayerView::ShakeAxis() const {
	return shakeAng.ToMat3();
}

/*
===================
idPlayerView::AngleOffset

  kickVector, a world space direction that the attack should 
===================
*/
/*
===================
[EN] idPlayerView::AngleOffset: returns the current camera kick rotation from damage or weapon recoil. While gameLocal.time < kickFinishTime it computes kickAngles * remaining_ms^2 * g_kickAmplitude (so the kick decays quadratically to zero at kickFinishTime) and clamps each of the three angles to [-70, +70] degrees; otherwise returns zero angles. The original banner comment above ("kickVector, a world space direction that the attack should") is a truncated leftover phrase.
     @return [EN] kick rotation as idAngles in degrees (pitch, yaw, roll); zero when no kick is active.
             [RU] поворот толчка как idAngles в градусах (тангаж, рыскание, крен); нули, когда толчка нет.
[RU] idPlayerView::AngleOffset: возвращает текущий поворот камеры от урона или отдачи оружия. Пока gameLocal.time < kickFinishTime, вычисляет kickAngles * remaining_ms^2 * g_kickAmplitude (толчок квадратично затухает к нулю в момент kickFinishTime) и ограничивает каждый из трёх углов диапазоном [-70, +70] градусов; иначе возвращает нулевые углы. Исходный комментарий-заголовок выше («kickVector, a world space direction that the attack should») — обрезанный фрагмент фразы.
===================
*/
idAngles idPlayerView::AngleOffset() const {
	// [EN] ang: result kick angles (degrees); zeroed first and filled only while a kick is active.
	// [RU] ang: итоговые углы толчка (градусы); сначала обнуляются и заполняются только при активном толчке.
	idAngles	ang;

	ang.Zero();

	if ( gameLocal.time < kickFinishTime ) {
		// [EN] offset: remaining kick time in milliseconds; squaring it produces the quadratic decay of the kick amplitude.
		// [RU] offset: оставшееся время толчка в миллисекундах; возведение в квадрат даёт квадратичное затухание амплитуды толчка.
		float offset = kickFinishTime - gameLocal.time;

		// [EN] g_kickAmplitude: cvar scaling the final kick amplitude (1.0 = authored values); line below clamps each axis to +/-70 degrees.
		// [RU] g_kickAmplitude: cvar-множитель итоговой амплитуды толчка (1.0 = авторские значения); строка ниже ограничивает каждую ось до +/-70 градусов.
		ang = kickAngles * offset * offset * g_kickAmplitude.GetFloat();

		for ( int i = 0 ; i < 3 ; i++ ) {
			if ( ang[i] > 70.0f ) {
				ang[i] = 70.0f;
			} else if ( ang[i] < -70.0f ) {
				ang[i] = -70.0f;
			}
		}
	}
	return ang;
}

/*
==================
idPlayerView::SingleView
==================
*/
/*
==================
[EN] idPlayerView::SingleView: draws one normal first-person frame. Returns if view is NULL. Places the 3D sound listener at the view pose (listener number player->entityNumber + 1; location/reverb zone name from hud's "location" state or "Undefined"). If the player's objective system is open, redraws it and skips the world. Otherwise copies the view, multiplies the axis by ShakeAxis() (shake applied at the last moment so it cannot cause consistency problems - original note), renders the world, and unless spectating or (third-person / g_skipViewEffects) draws overlays: active screen blobs, HUD (player->DrawHUD), armor damage pulse, low-health tunnel vision, berserk fade overlay and bfgVision overlay. Finally, if g_testPostProcess cvar names a material, draws it over everything (or clears the cvar and prints "Material not found.").
     @param hud [EN] HUD user interface (may be NULL: used for the location string and passed to player->DrawHUD).
               [RU] интерфейс HUD (может быть NULL: используется для строки локации и передаётся в player->DrawHUD).
     @param view [EN] render view to draw; copied before shaking, may be NULL (returns immediately).
                 [RU] вид для отрисовки; копируется перед тряской, может быть NULL (тогда сразу выход).
[RU] idPlayerView::SingleView: рисует один обычный кадр от первого лица. Выходит, если view == NULL. Ставит слушателя 3D-звука в положение вида (номер слушателя player->entityNumber + 1; имя локации/зоны реверберации из состояния hud "location" или "Undefined"). Если у игрока открыта система целей, перерисовывает её и пропускает мир. Иначе копирует вид, умножает ось на ShakeAxis() (тряска применяется в последний момент, чтобы не ломать согласованность — примечание оригинала), рендерит мир и, если игрок не наблюдатель и не (третье лицо / g_skipViewEffects), рисует накладки: активные blob-накладки, HUD (player->DrawHUD), пульс урона по броне, туннельное зрение при низком здоровье, оверлей берсерка и оверлей bfgVision. В конце, если cvar g_testPostProcess задаёт материал, рисует его поверх всего (или очищает cvar и печатает "Material not found.").
==================
*/
void idPlayerView::SingleView( idUserInterface *hud, const renderView_t *view ) {

	// normal rendering
	// [EN] No view to render: return without touching anything.
	// [RU] Нет вида для отрисовки: выходим, ничего не трогая.
	if ( !view ) {
		return;
	}

	// place the sound origin for the player
	// [EN] PlaceListener: moves the 3D audio listener to the view origin/axis; listener slot = entityNumber + 1 (slot 0 is the menu listener); the last argument is the reverb location name from the HUD state or "Undefined".
	// [RU] PlaceListener: перемещает слушателя 3D-звука в позицию/ось вида; слот слушателя = entityNumber + 1 (слот 0 — слушатель меню); последний аргумент — имя зоны реверберации из состояния HUD или "Undefined".
	gameSoundWorld->PlaceListener( view->vieworg, view->viewaxis, player->entityNumber + 1, gameLocal.time, hud ? hud->State().GetString( "location" ) : "Undefined" );

	// if the objective system is up, don't do normal drawing
	// [EN] When the PDA/objective system is open, only redraw it (Redraw) and return, skipping the 3D scene and HUD.
	// [RU] Когда открыта система целей/PDA, только перерисовываем её (Redraw) и выходим, пропуская 3D-сцену и HUD.
	if ( player->objectiveSystemOpen ) {
		player->objectiveSystem->Redraw( gameLocal.time );
		return;
	}

	// hack the shake in at the very last moment, so it can't cause any consistency problems
	// [EN] hackedView: local copy of the view so the shake rotation can be applied without modifying the caller's const view. Translation of the original note above: the shake is hacked in at the very last moment so it cannot cause any consistency problems (e.g. with sound listener or prediction).
	// [RU] hackedView: локальная копия вида, чтобы применить поворот тряски, не меняя const view вызывающего. Перевод исходного комментария выше: тряска «взводится» в самый последний момент, чтобы не вызывать проблем согласованности (например, со слушателем звука или предсказанием).
	renderView_t	hackedView = *view;
	// [EN] Apply the sound shake rotation to the view axis; *= ShakeAxis() composes the camera orientation with the shake angles.
	// [RU] Применяем поворот звуковой тряски к оси вида; *= ShakeAxis() совмещает ориентацию камеры с углами тряски.
	hackedView.viewaxis = hackedView.viewaxis * ShakeAxis();

	gameRenderWorld->RenderScene( &hackedView );

	// [EN] Spectators see the bare world view without blobs, HUD or post overlays.
	// [RU] Наблюдатели видят голый вид мира без накладок, HUD и оверлеев.
	if ( player->spectating ) {
		return;
	}

	// draw screen blobs
	// [EN] Screen effects are drawn only in first person (pm_thirdPerson == false) and when view effects are not skipped by g_skipViewEffects.
	// [RU] Экранные эффекты рисуются только от первого лица (pm_thirdPerson == false) и если эффекты вида не отключены через g_skipViewEffects.
	if ( !pm_thirdPerson.GetBool() && !g_skipViewEffects.GetBool() ) {
		for ( int i = 0 ; i < MAX_SCREEN_BLOBS ; i++ ) {
			// [EN] blob: pointer to the current overlay slot; slots with finishTime <= now are already expired and skipped.
			// [RU] blob: указатель на текущий слот накладки; слоты с finishTime <= now уже истекли и пропускаются.
			screenBlob_t	*blob = &screenBlobs[i];
			if ( blob->finishTime <= gameLocal.time ) {
				continue;
			}
			
			// [EN] Drift: move the blob down by driftAmount HUD pixels each rendered frame (blood spray fall; 0 for static marks).
			// [RU] Снос: сдвигаем накладку вниз на driftAmount пикселей HUD каждый отрисованный кадр (стекание брызг; 0 для статичных следов).
			blob->y += blob->driftAmount;

			// [EN] fade: linear alpha 1 -> 0 over the blob lifetime in ms (remaining / total); values above 1 (before startFadeTime? or same-time spawn) are clamped to 1.
			// [RU] fade: линейная альфа 1 -> 0 за время жизни накладки в мс (остаток / всего); значения выше 1 (если startFadeTime ещё впереди или равны) ограничиваются до 1.
			float	fade = (float)( blob->finishTime - gameLocal.time ) / ( blob->finishTime - blob->startFadeTime );
			if ( fade > 1.0f ) {
				fade = 1.0f;
			}
			if ( fade ) {
				// [EN] SetColor4 tints the DrawStretchPic below: white RGB with alpha = fade; DrawStretchPic maps the blob's s1/t1..s2/t2 texture rectangle into its x,y,w,h screen rectangle.
				// [RU] SetColor4 задаёт оттенок для DrawStretchPic ниже: белый RGB с альфой fade; DrawStretchPic отображает текстурный прямоугольник накладки s1/t1..s2/t2 в экранный прямоугольник x,y,w,h.
				renderSystem->SetColor4( 1,1,1,fade );
				renderSystem->DrawStretchPic( blob->x, blob->y, blob->w, blob->h,blob->s1, blob->t1, blob->s2, blob->t2, blob->material );
			}
		}
		// [EN] Draw the player's HUD (crosshair, weapon/status panels) on top of the scene; hud may be NULL.
		// [RU] Рисуем HUD игрока (прицел, панели оружия/статуса) поверх сцены; hud может быть NULL.
		player->DrawHUD( hud );

		// armor impulse feedback
		// [EN] armorPulse: normalized time since the last armor hit (player->lastArmorPulse in ms) over a 250 ms window; in (0..1) an armorMaterial overlay is drawn with alpha (1 - armorPulse), fading out over 250 ms.
		// [RU] armorPulse: нормированное время с последнего удара по броне (player->lastArmorPulse в мс) за окно 250 мс; в (0..1) рисуется оверлей armorMaterial с альфой (1 - armorPulse), гаснущей за 250 мс.
		float	armorPulse = ( gameLocal.time - player->lastArmorPulse ) / 250.0f;

		if ( armorPulse > 0.0f && armorPulse < 1.0f ) {
			renderSystem->SetColor4( 1, 1, 1, 1.0 - armorPulse );
			renderSystem->DrawStretchPic( 0, 0, 640, 480, 0, 0, 1, 1, armorMaterial );
		}


		// tunnel vision
		// [EN] health: hit points used for tunnel vision; g_testHealthVision cvar overrides it when non-zero (debug), otherwise player->health.
		// [RU] health: здоровье для туннельного зрения; при ненулевом cvar g_testHealthVision переопределяется им (отладка), иначе берётся player->health.
		float	health = 0.0f;
		if ( g_testHealthVision.GetFloat() != 0.0f ) {
			health = g_testHealthVision.GetFloat();
		} else {
			health = player->health;
		}
		// [EN] alpha: tunnel-vision opacity derived from health/100 clamped to 0..1 (alpha 1 = full health = no overlay; alpha 0 = dead/zero health = full overlay). Note the original draws tunnelMaterial only when alpha < 1.0.
		// [RU] alpha: непрозрачность туннельного зрения из health/100 с ограничением 0..1 (1 = полное здоровье = оверлея нет; 0 = смерть/нет здоровья = полный оверлей). В оригинале tunnelMaterial рисуется только при alpha < 1.0.
		float alpha = health / 100.0f;
		if ( alpha < 0.0f ) {
			alpha = 0.0f;
		}
		if ( alpha > 1.0f ) {
			alpha = 1.0f;
		}

		if ( alpha < 1.0f  ) {
			// [EN] Tunnel-vision tint: R channel = lastDamageTime in seconds (recent damage reddens the overlay; when dead it uses current game time in seconds), G/B = 1, alpha = health-based alpha (0 when dead). Original behavior: uses time values directly as a color channel.
			// [RU] Оттенок туннельного зрения: канал R = lastDamageTime в секундах (недавний урон краснит оверлей; при смерти берётся текущее игровое время в секундах), G/B = 1, альфа = alpha по здоровью (0 при смерти). Особенность оригинала: значения времени используются прямо как цветовой канал.
			renderSystem->SetColor4( ( player->health <= 0.0f ) ? MS2SEC( gameLocal.time ) : lastDamageTime, 1.0f, 1.0f, ( player->health <= 0.0f ) ? 0.0f : alpha );
			renderSystem->DrawStretchPic( 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, 1.0f, 1.0f, tunnelMaterial );
		}

		// [EN] Berserk powerup overlay: remaining ms = inventory.powerupEndTime[BERSERK] - gameLocal.time; while active, alpha is 1 until the last 10 seconds, then fades linearly (remaining_ms / 10000).
		// [RU] Оверлей силы берсерка: оставшиеся мс = inventory.powerupEndTime[BERSERK] - gameLocal.time; пока сила активна, альфа равна 1 до последних 10 секунд, затем линейно убывает (остаток_мс / 10000).
		if ( player->PowerUpActive(BERSERK) ) {
			int berserkTime = player->inventory.powerupEndTime[ BERSERK ] - gameLocal.time;
			if ( berserkTime > 0 ) {
				// start fading if within 10 seconds of going away
				alpha = (berserkTime < 10000) ? (float)berserkTime / 10000 : 1.0f;
				renderSystem->SetColor4( 1.0f, 1.0f, 1.0f, alpha );
				renderSystem->DrawStretchPic( 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, 1.0f, 1.0f, berserkMaterial );
			}
		}

		// [EN] BFG vision overlay: while bfgVision is true, bfgMaterial is stretched over the full screen opaque white.
		// [RU] Оверлей видения BFG: пока bfgVision истинно, bfgMaterial растягивается на весь экран непрозрачным белым.
		if ( bfgVision ) {
			renderSystem->SetColor4( 1.0f, 1.0f, 1.0f, 1.0f );
			renderSystem->DrawStretchPic( 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, 1.0f, 1.0f, bfgMaterial );
		}
		
	}

	// [EN] Translation of the original note above: test a single material drawn over everything. g_testPostProcess is a cvar holding a material name; if the material is not found it prints "Material not found." and clears the cvar, otherwise draws it full-screen.
	// [RU] Перевод исходного комментария выше: тест одного материала, нарисованного поверх всего. g_testPostProcess — cvar с именем материала; если материал не найден, печатается "Material not found." и cvar очищается, иначе материал рисуется на весь экран.
	// test a single material drawn over everything
	if ( g_testPostProcess.GetString()[0] ) {
		// [EN] mtr: looked-up test material (false = missing material must not trigger the usual error material); may be NULL.
		// [RU] mtr: найденный тестовый материал (false = при отсутствии не подставлять стандартный материал-ошибку); может быть NULL.
		const idMaterial *mtr = declManager->FindMaterial( g_testPostProcess.GetString(), false );
		if ( !mtr ) {
			common->Printf( "Material not found.\n" );
			g_testPostProcess.SetString( "" );
		} else {
			renderSystem->SetColor4( 1.0f, 1.0f, 1.0f, 1.0f );
			renderSystem->DrawStretchPic( 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, 1.0f, 1.0f, mtr );
		}
	}
}

/*
===================
idPlayerView::DoubleVision
===================
*/
/*
===================
[EN] idPlayerView::DoubleVision: draws the scene with a horizontal double-image effect. If g_doubleVision is off, falls back to SingleView. Otherwise scale = min(offset * g_dvAmplitude, 0.5) (offset is the remaining effect time in ms, or pct*offset from InfluenceVision) and shift = abs(scale * sin(sqrt(offset) * g_dvFrequency)). The scene is rendered into a 512x256 texture ("_scratch"), captured via CaptureRenderToImage and then drawn twice as dvMaterial shifted left/right. Berserk active at gameLocal.time tints the overlay red (G/B set to 0).
     @param hud [EN] HUD passed to SingleView for the captured scene.
               [RU] HUD, передаваемый в SingleView для захватываемой сцены.
     @param view [EN] render view to draw (may be NULL; SingleView returns on NULL).
                 [RU] вид для отрисовки (может быть NULL; SingleView при NULL выходит).
     @param offset [EN] effect strength/time in milliseconds; controls amplitude (capped via scale 0.5) and sine frequency.
                   [RU] сила/время эффекта в миллисекундах; задаёт амплитуду (через ограничение scale 0.5) и частоту синуса.
[RU] idPlayerView::DoubleVision: рисует сцену с эффектом горизонтального двоения. Если g_doubleVision выключен — обычный SingleView. Иначе scale = min(offset * g_dvAmplitude, 0.5) (offset — оставшееся время эффекта в мс либо pct*offset из InfluenceVision), а shift = abs(scale * sin(sqrt(offset) * g_dvFrequency)). Сцена рендерится в текстуру 512x256 ("_scratch"), захватывается через CaptureRenderToImage и дважды рисуется как dvMaterial со сдвигом влево/вправо. Активный берсерк на gameLocal.time тонирует оверлей в красный (G/B = 0).
===================
*/
void idPlayerView::DoubleVision( idUserInterface *hud, const renderView_t *view, int offset ) {

	// [EN] g_doubleVision: cvar master switch; when disabled, draw the plain single view and return.
	// [RU] g_doubleVision: главный cvar-переключатель; если выключен, рисуем обычный одиночный вид и выходим.
	if ( !g_doubleVision.GetBool() ) {
		SingleView( hud, view );
		return;
	}

	// [EN] scale: shift amplitude from offset * g_dvAmplitude cvar, capped at 0.5 texture units; shift: horizontal texture shift = |scale * sin(sqrt(offset) * g_dvFrequency)| (g_dvFrequency cvar controls oscillation speed).
	// [RU] scale: амплитуда сдвига из offset * cvar g_dvAmplitude, ограничена 0.5 текстурной единицы; shift: горизонтальный текстурный сдвиг = |scale * sin(sqrt(offset) * g_dvFrequency)| (cvar g_dvFrequency задаёт скорость колебаний).
	float	scale = offset * g_dvAmplitude.GetFloat();
	if ( scale > 0.5f ) {
		scale = 0.5f;
	}
	float shift = scale * sin( sqrtf( offset ) * g_dvFrequency.GetFloat() ); 
	shift = fabs( shift );

	// if double vision, render to a texture
	// [EN] Render-to-texture: CropRenderSize sets a 512x256 target (true = allow non-power-of-two/smaller target), SingleView draws the scene into it, CaptureRenderToImage("_scratch") copies it into the named image and UnCrop restores the screen.
	// [RU] Рендер в текстуру: CropRenderSize задаёт цель 512x256 (true = разрешить не-степень-двойки/уменьшенную цель), SingleView рисует туда сцену, CaptureRenderToImage("_scratch") копирует её в именованное изображение, UnCrop возвращает экран.
	renderSystem->CropRenderSize( 512, 256, true );
	SingleView( hud, view );
	renderSystem->CaptureRenderToImage( "_scratch" );
	renderSystem->UnCrop();

	// carry red tint if in berserk mode
	// [EN] color: overlay tint (white normally; while BERSERK powerup hasn't expired, G and B are set to 0 giving red).
	// [RU] color: оттенок оверлея (обычно белый; пока не истёк бонус BERSERK, G и B обнуляются, давая красный).
	idVec4 color(1, 1, 1, 1);
	if ( gameLocal.time < player->inventory.powerupEndTime[ BERSERK ] ) {
		color.y = 0;
		color.z = 0;
	}

	// [EN] First copy: dvMaterial (the captured "_scratch" image) stretched over the whole virtual 640x480 screen, sampled with u from shift to 1 (shifted right) and v from 0 to 1, opaque tint color.
	// [RU] Первая копия: dvMaterial (захваченное изображение "_scratch") на весь виртуальный экран 640x480, выборка u от shift до 1 (сдвиг вправо) и v от 0 до 1, непрозрачный оттенок color.
	renderSystem->SetColor4( color.x, color.y, color.z, 1.0f );
	renderSystem->DrawStretchPic( 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, shift, 1, 1, 0, dvMaterial );
	// [EN] Second copy: alpha 0.5, sampled with u from 0 to 1-shift (shifted left) and v from 1 to 0 (vertically flipped - original behavior) to complete the double-image blend.
	// [RU] Вторая копия: альфа 0.5, выборка u от 0 до 1-shift (сдвиг влево) и v от 1 до 0 (вертикально перевёрнута — так в оригинале), завершает смешение двойного изображения.
	renderSystem->SetColor4( color.x, color.y, color.z, 0.5f );
	renderSystem->DrawStretchPic( 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 1, 1-shift, 0, dvMaterial );
}

/*
===================
idPlayerView::BerserkVision
===================
*/
/*
===================
[EN] idPlayerView::BerserkVision: draws the berserk powerup distortion: renders the normal view into a 512x256 texture, captures it to "_scratch" and draws it full-screen through dvMaterial with the texture coordinates flipped vertically (t from 1 to 0).
     @param hud [EN] HUD passed to SingleView for the captured scene.
               [RU] HUD, передаваемый в SingleView для захватываемой сцены.
     @param view [EN] render view to draw.
                 [RU] вид для отрисовки.
[RU] idPlayerView::BerserkVision: рисует искажение от силы берсерка: рендерит обычный вид в текстуру 512x256, захватывает её в "_scratch" и выводит на весь экран через dvMaterial с вертикально перевёрнутыми текстурными координатами (t от 1 до 0).
===================
*/
void idPlayerView::BerserkVision( idUserInterface *hud, const renderView_t *view ) {
	renderSystem->CropRenderSize( 512, 256, true );
	SingleView( hud, view );
	renderSystem->CaptureRenderToImage( "_scratch" );
	renderSystem->UnCrop();
	renderSystem->SetColor4( 1.0f, 1.0f, 1.0f, 1.0f );
	renderSystem->DrawStretchPic( 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 1, 1, 0, dvMaterial );
}


/*
=================
idPlayerView::Flash

flashes the player view with the given color
=================
*/
/*
=================
[EN] idPlayerView::Flash: flashes the player view (translation of the original banner above: flashes the player view with the given color). Original-code quirk: it calls Fade(transparent black, time) and then sets fadeFromColor = colorWhite, so the screen starts white and fades to transparent; the color parameter is not actually used by the implementation (the flash is always white).
     @param color [EN] intended flash color, but ignored by the original implementation.
                  [RU] задуманный цвет вспышки, но оригинальной реализацией игнорируется.
     @param time [EN] flash duration in milliseconds (<= 0 = instantaneous).
                 [RU] длительность вспышки в миллисекундах (<= 0 = мгновенно).
[RU] idPlayerView::Flash: вспышка вида игрока (перевод исходного заголовка выше: вспыхивает вид игрока заданным цветом). Особенность оригинала: метод вызывает Fade(прозрачный чёрный, time) и затем ставит fadeFromColor = colorWhite, поэтому экран начинает с белого и гаснет в прозрачный; параметр color реализацией фактически не используется (вспышка всегда белая).
=================
*/
void idPlayerView::Flash(idVec4 color, int time ) {
	Fade(idVec4(0, 0, 0, 0), time);
	fadeFromColor = colorWhite;
}

/*
=================
idPlayerView::Fade

used for level transition fades
assumes: color.w is 0 or 1
=================
*/
/*
=================
[EN] idPlayerView::Fade: starts a full-screen color fade (used for level transitions; original banner notes it assumes color.w is 0 or 1). If no fade is running (fadeTime == 0), fadeFromColor becomes opaque black with alpha (1 - color.w); otherwise it becomes the current fadeColor so the new fade continues smoothly from the visible state. fadeToColor = color. For time <= 0 the fade is instantaneous: fadeRate = 0, fadeColor = fadeToColor, time = 0; otherwise fadeRate = 1.0f / time. fadeTime is set to gameLocal.realClientTime + time, with a special case: if realClientTime == 0 and time == 0, fadeTime = 1 (so a fade requested before client time starts is still considered active). ScreenFade() performs the actual drawing/interpolation.
     @param color [EN] target RGBA color (color.w = 1 fully covers the screen, 0 = transparent).
                  [RU] целевой цвет RGBA (color.w = 1 полностью закрывает экран, 0 = прозрачный).
     @param time [EN] fade duration in milliseconds; <= 0 applies immediately.
                 [RU] длительность затемнения в миллисекундах; <= 0 применяет его сразу.
[RU] idPlayerView::Fade: запускает полноэкранное затемнение (используется для переходов между уровнями; в исходном заголовке отмечено допущение, что color.w равен 0 или 1). Если затемнение не идёт (fadeTime == 0), fadeFromColor становится непрозрачным чёрным с альфой (1 - color.w); иначе берётся текущий fadeColor, чтобы новое затемнение продолжилось плавно. fadeToColor = color. При time <= 0 затемнение мгновенное: fadeRate = 0, fadeColor = fadeToColor, time = 0; иначе fadeRate = 1.0f / time. fadeTime = gameLocal.realClientTime + time, с особым случаем: если realClientTime == 0 и time == 0, fadeTime = 1 (запрошенное до старта клиентского времени затемнение всё равно считается активным). Отрисовку/интерполяцию выполняет ScreenFade().
=================
*/
void idPlayerView::Fade( idVec4 color, int time ) {

	// [EN] Choose the starting color: if no fade is active (fadeTime == 0), start from black whose alpha is 1 - target alpha (fading to transparent starts from opaque black, fading to opaque starts from transparent). If a fade is already running, start from its current interpolated color for a smooth continuation.
	// [RU] Выбор начального цвета: если затемнение не идёт (fadeTime == 0), начинаем с чёрного с альфой 1 - альфа_цели (переход в прозрачный начинается с непрозрачного чёрного, переход в непрозрачный — с прозрачного). Если затемнение уже идёт — от текущего интерполированного цвета для плавного продолжения.
	if ( !fadeTime ) {
		fadeFromColor.Set( 0.0f, 0.0f, 0.0f, 1.0f - color[ 3 ] );
	} else {
		fadeFromColor = fadeColor;
	}
	fadeToColor = color;

	// [EN] Instant fade: no rate, snap the color immediately. Otherwise linear rate per millisecond.
	// [RU] Мгновенное затемнение: скорость 0, цвет сразу становится целевым. Иначе линейная скорость за миллисекунду.
	if ( time <= 0 ) {
		fadeRate = 0;
		time = 0;
		fadeColor = fadeToColor;
	} else {
		fadeRate = 1.0f / ( float )time;
	}

	// [EN] Special case before client time starts (realClientTime == 0): a zero-duration fade would set fadeTime = 0 (meaning "no fade"), so it is stored as 1 instead. Otherwise the fade deadline is realClientTime + time.
	// [RU] Особый случай до запуска клиентского времени (realClientTime == 0): нулевая длительность дала бы fadeTime = 0 («затемнения нет»), поэтому записывается 1. Иначе срок затемнения = realClientTime + time.
	if ( gameLocal.realClientTime == 0 && time == 0 ) {
		fadeTime = 1;
	} else {
		fadeTime = gameLocal.realClientTime + time;
	}
}

/*
=================
idPlayerView::ScreenFade
=================
*/
/*
=================
[EN] idPlayerView::ScreenFade: draws the currently active full-screen fade. Does nothing when fadeTime == 0. msec = fadeTime - realClientTime (remaining ms). If msec <= 0 the fade has finished: fadeColor snaps to fadeToColor and fadeTime becomes 0 when the target alpha is 0 (a persistent opaque target stays active). While msec > 0, t = msec * fadeRate (1 at start -> 0 at end) and fadeColor = fadeFromColor * t + fadeToColor * (1 - t). If the resulting color has non-zero alpha, it fills the screen with the "_white" material stretched to 640x480 tinted by fadeColor.
[RU] idPlayerView::ScreenFade: рисует текущее активное полноэкранное затемнение. Ничего не делает при fadeTime == 0. msec = fadeTime - realClientTime (остаток в мс). Если msec <= 0, затемнение завершено: fadeColor становится fadeToColor, а fadeTime обнуляется, когда целевая альфа равна 0 (постоянная непрозрачная цель остаётся активной). Пока msec > 0, t = msec * fadeRate (1 в начале -> 0 в конце) и fadeColor = fadeFromColor * t + fadeToColor * (1 - t). Если у итогового цвета альфа не ноль, экран заливается материалом "_white", растянутым на 640x480, с оттенком fadeColor.
=================
*/
void idPlayerView::ScreenFade() {
	// [EN] msec: remaining fade time in milliseconds; t: normalized interpolation factor (1 -> 0 as the fade progresses).
	// [RU] msec: оставшееся время затемнения в миллисекундах; t: нормированный коэффициент интерполяции (1 -> 0 по ходу затемнения).
	int		msec;
	float	t;

	if ( !fadeTime ) {
		return;
	}

	msec = fadeTime - gameLocal.realClientTime;

	if ( msec <= 0 ) {
		fadeColor = fadeToColor;
		if ( fadeColor[ 3 ] == 0.0f ) {
			fadeTime = 0;
		}
	} else {
		t = ( float )msec * fadeRate;
		fadeColor = fadeFromColor * t + fadeToColor * ( 1.0f - t );
	}

	if ( fadeColor[ 3 ] != 0.0f ) {
		// [EN] Draw the fade: "_white" material stretched over the 640x480 virtual screen, tinted by RGBA fadeColor; "_white" is looked up by name every call (owned by declManager).
		// [RU] Рисуем затемнение: материал "_white" на виртуальный экран 640x480 с оттенком RGBA fadeColor; "_white" ищется по имени при каждом вызове (принадлежит declManager).
		renderSystem->SetColor4( fadeColor[ 0 ], fadeColor[ 1 ], fadeColor[ 2 ], fadeColor[ 3 ] );
		renderSystem->DrawStretchPic( 0, 0, 640, 480, 0, 0, 1, 1, declManager->FindMaterial( "_white" ) );
	}
}

/*
===================
idPlayerView::InfluenceVision
===================
*/
/*
===================
[EN] idPlayerView::InfluenceVision: draws the view under an influence artifact/entity. Computes distance from the influence entity to the player in world units and pct (closeness): if a radius is set and distance < radius, pct = 1 - distance/radius (1 at the entity, 0 at the radius edge). Original quirk: outside the radius (or when no radius is set) pct stays at its initial value 1.0. If the player has an influence material, draws SingleView, captures it to "_currentRender" and overlays the material with alpha pct. If there is no material and no influence entity, draws plain SingleView. Otherwise (entity without material) uses DoubleVision with offset = pct * (25 + sin(gameLocal.time)).
     @param hud [EN] HUD user interface to draw.
               [RU] интерфейс HUD для отрисовки.
     @param view [EN] render view to draw.
                 [RU] вид для отрисовки.
[RU] idPlayerView::InfluenceVision: рисует вид под действием артефакта/сущности влияния. Вычисляет расстояние от сущности влияния до игрока в мировых юнитах и pct (близость): если радиус задан и distance < radius, то pct = 1 - distance/radius (1 у сущности, 0 на границе радиуса). Особенность оригинала: вне радиуса (или если радиус не задан) pct остаётся начальным 1.0. Если у игрока есть материал влияния, рисуется SingleView, захватывается в "_currentRender" и поверх накладывается материал с альфой pct. Если материала нет и сущности влияния нет — обычный SingleView. Иначе (сущность без материала) — DoubleVision со смещением pct * (25 + sin(gameLocal.time)).
===================
*/
void idPlayerView::InfluenceVision( idUserInterface *hud, const renderView_t *view ) {

	// [EN] distance: 3D distance in world units from the influence entity's physics origin to the player's origin; pct: strength 0..1 (1 = strong effect / fallback).
	// [RU] distance: расстояние в мировых юнитах от физического origin сущности влияния до origin игрока; pct: сила 0..1 (1 = сильный эффект / значение по умолчанию).
	float distance = 0.0f;
	float pct = 1.0f;
	if ( player->GetInfluenceEntity() ) {
		distance = ( player->GetInfluenceEntity()->GetPhysics()->GetOrigin() - player->GetPhysics()->GetOrigin() ).Length();
		// [EN] Closeness formula: pct = 1 - clamp(distance / radius, 0, 1). Note ClampFloat is called with (0.0f, 1.0f) bounds in original code (see idMath::ClampFloat argument order: min, max, value); inside the branch distance/radius is already in 0..1.
		// [RU] Формула близости: pct = 1 - clamp(distance / radius, 0, 1). Заметим: в оригинале ClampFloat вызывается с границами (0.0f, 1.0f); внутри ветки distance/radius и так в 0..1.
		if ( player->GetInfluenceRadius() != 0.0f && distance < player->GetInfluenceRadius() ) {
			pct = distance / player->GetInfluenceRadius();
			pct = 1.0f - idMath::ClampFloat( 0.0f, 1.0f, pct );
		}
	}
		// [EN] Material mode: draw the normal view, capture the rendered frame to "_currentRender", then draw the influence material full-screen tinted white with alpha pct (overlay strength grows as the player approaches the entity).
		// [RU] Режим материала: рисуем обычный вид, захватываем кадр в "_currentRender", затем рисуем материал влияния на весь экран белым оттенком с альфой pct (сила оверлея растёт по мере приближения к сущности).
	if ( player->GetInfluenceMaterial() ) {
		SingleView( hud, view );
		renderSystem->CaptureRenderToImage( "_currentRender" );
		renderSystem->SetColor4( 1.0f, 1.0f, 1.0f, pct );
		renderSystem->DrawStretchPic( 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, 1.0f, 1.0f, player->GetInfluenceMaterial() );
	// [EN] No material and no entity (no influence at all): just draw the normal view and return.
	// [RU] Нет ни материала, ни сущности (влияния нет): просто рисуем обычный вид и выходим.
	} else if ( player->GetInfluenceEntity() == NULL ) {
		SingleView( hud, view );
		return;
	// [EN] Entity without a material: distort the view with DoubleVision. Original behavior: offset = pct * (25 + sinf(gameLocal.time)) — gameLocal.time in ms is passed directly to sinf and the result is treated as an effect time in ms.
	// [RU] Сущность без материала: искажаем вид через DoubleVision. Так в оригинале: offset = pct * (25 + sinf(gameLocal.time)) — gameLocal.time в мс передаётся прямо в sinf, а результат трактуется как время эффекта в мс.
	} else {
		int offset =  25 + sinf( gameLocal.time );
		DoubleVision( hud, view, pct * offset );
	}
}

/*
===================
idPlayerView::RenderPlayerView
===================
*/
/*
===================
[EN] idPlayerView::RenderPlayerView: main per-frame entry point that draws the first-person view. Takes the player's current render view via player->GetRenderView(). If g_skipViewEffects is set it draws only SingleView (no fade/overlays logic here). Otherwise it chooses: influence material or entity -> InfluenceVision; active double vision (gameLocal.time < dvFinishTime) -> DoubleVision with remaining ms; active BERSERK powerup -> BerserkVision; else SingleView. Unless effects are skipped it then calls ScreenFade(). Finally, in multiplayer clients (gameLocal.isClient) with net_clientLagOMeter enabled and a valid lagoMaterial, it draws the 64x64 lagometer icon at screen position (10, 380) of the virtual 640x480 screen.
     @param hud [EN] HUD user interface passed to the selected view method (may be NULL).
               [RU] интерфейс HUD, передаваемый в выбранный метод вида (может быть NULL).
[RU] idPlayerView::RenderPlayerView: главная точка входа на кадр для отрисовки вида от первого лица. Берёт текущий render view игрока через player->GetRenderView(). Если включён g_skipViewEffects, рисуется только SingleView. Иначе выбор: материал или сущность влияния -> InfluenceVision; активное двойное зрение (gameLocal.time < dvFinishTime) -> DoubleVision с остатком мс; активный бонус BERSERK -> BerserkVision; иначе SingleView. Если эффекты не пропущены, затем вызывается ScreenFade(). В конце у клиентов мультиплеера (gameLocal.isClient) при включённом net_clientLagOMeter и валидном lagoMaterial рисуется иконка лагометра 64x64 в позиции (10, 380) виртуального экрана 640x480.
===================
*/
void idPlayerView::RenderPlayerView( idUserInterface *hud ) {
	// [EN] view: borrowed pointer to the player's current render view for this frame (owned by player); passed to all drawing branches.
	// [RU] view: заимствованный указатель на текущий render view игрока для этого кадра (принадлежит игроку); передаётся во все ветки отрисовки.
	const renderView_t *view = player->GetRenderView();

	// [EN] g_skipViewEffects: cvar that bypasses double vision, berserk, influence, blobs and fade (used e.g. for screenshots/debug), leaving the plain single view.
	// [RU] g_skipViewEffects: cvar, отключающий двойное зрение, берсерка, влияние, накладки и затемнение (например, для скриншотов/отладки); остаётся обычный одиночный вид.
	if ( g_skipViewEffects.GetBool() ) {
		SingleView( hud, view );
	} else {
	// [EN] Priority order of effects (first match wins): influence > damage double vision > berserk powerup > normal single view.
	// [RU] Порядок приоритета эффектов (срабатывает первый подходящий): влияние > двойное зрение от урона > берсерк > обычный вид.
		if ( player->GetInfluenceMaterial() || player->GetInfluenceEntity() ) {
			InfluenceVision( hud, view );
	// [EN] Damage double vision is active until dvFinishTime; the remaining time in milliseconds drives the effect strength in DoubleVision.
	// [RU] Двойное зрение от урона активно до dvFinishTime; оставшееся время в миллисекундах задаёт силу эффекта в DoubleVision.
		} else if ( gameLocal.time < dvFinishTime ) {
			DoubleVision( hud, view, dvFinishTime - gameLocal.time );
		} else if ( player->PowerUpActive( BERSERK ) ) {
			BerserkVision( hud, view );
		} else {
			SingleView( hud, view );
		}
		ScreenFade();
	}

	// [EN] Multiplayer client lagometer: cvar net_clientLagOMeter, material must have been found (lagoMaterial != NULL) and this must be a network client (gameLocal.isClient). DrawStretchPic(10, 380, 64, 64, 0,0,1,1) places the 64x64 icon near the bottom-left of the 640x480 screen.
	// [RU] Лагометр клиента мультиплеера: cvar net_clientLagOMeter, материал должен быть найден (lagoMaterial != NULL) и это должен быть сетевой клиент (gameLocal.isClient). DrawStretchPic(10, 380, 64, 64, 0,0,1,1) рисует иконку 64x64 внизу слева на экране 640x480.
	if ( net_clientLagOMeter.GetBool() && lagoMaterial && gameLocal.isClient ) {
		renderSystem->SetColor4( 1.0f, 1.0f, 1.0f, 1.0f );
		renderSystem->DrawStretchPic( 10.0f, 380.0f, 64.0f, 64.0f, 0.0f, 0.0f, 1.0f, 1.0f, lagoMaterial );
	}	
}

