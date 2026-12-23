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

#ifndef __GAME_PLAYERVIEW_H__
#define __GAME_PLAYERVIEW_H__

/*
===============================================================================

[EN] File overview (PlayerView.h): declares idPlayerView, the per-player owner of
     first-person screen effects, and screenBlob_t, one 2D overlay (damage claw
     mark, blood spray, etc.) drawn on top of the rendered scene. idPlayerView is
     a plain C++ object (not an entity): each idPlayer owns one, and once per
     frame RenderPlayerView() picks how to draw the scene (normal, double vision,
     berserk, influence) and overlays HUD effects, fades and shake.
     Terms: material = idMaterial shader description owned by declManager;
     renderView_t = camera description (origin, axis, FOV, time) for a frame;
     gameLocal.time = server/game time in ms; gameLocal.realClientTime = client
     real time in ms used for UI fades; HUD = idUserInterface drawn on screen;
     blob = semi-transparent 2D picture stretched over the screen; cvar = console
     variable (g_* setting adjustable from the console).

[RU] Обзор файла (PlayerView.h): объявляет idPlayerView — владельца экранных
     эффектов вида от первого лица у каждого игрока, и screenBlob_t — одну 2D-
     накладку (след от удара, брызги крови и т.п.), рисуемую поверх сцены.
     idPlayerView — обычный C++-объект (не сущность): принадлежит idPlayer, и раз
     в кадр RenderPlayerView() выбирает способ отрисовки сцены (обычный, двойное
     зрение, берсерк, влияние) и накладывает HUD-эффекты, затемнения и тряску.
     Термины: материал (material) — описание шейдера idMaterial, принадлежит
     declManager; renderView_t — описание камеры (позиция, ось, FOV, время) на
     кадр; gameLocal.time — игровое время в мс; gameLocal.realClientTime —
     реальное клиентское время в мс для UI-затемнений; HUD — интерфейс
     idUserInterface на экране; blob — полупрозрачная 2D-картинка на весь экран; cvar — консольная переменная (настройка g_*, изменяемая из консоли).

===============================================================================
*/
// [EN] (translation of the existing comment) Original note: "Player view."
// [RU] (перевод существующего комментария) Исходная заметка: «Вид игрока».
/*
===============================================================================

  Player view.

===============================================================================
*/

// [EN] (translation of the existing comment) Original note: "screenBlob_t are for the on-screen damage claw marks, etc"
// [RU] (перевод существующего комментария) Исходная заметка: «screenBlob_t предназначены для экранных следов от ударов, царапин и т.п.»
// screenBlob_t are for the on-screen damage claw marks, etc
/*
====================
[EN] screenBlob_t: one 2D screen overlay (for example a damage claw mark or blood
     spray) drawn on top of the 3D view. Coordinates and sizes are in HUD pixels
     for the 640x480 virtual screen; the blob fades out linearly between
     startFadeTime and finishTime and may drift downward each frame.
[RU] screenBlob_t: одна 2D-накладка на экран (например, след от удара или брызги
     крови), рисуемая поверх 3D-вида. Координаты и размеры — в пикселях HUD для
     виртуального экрана 640x480; накладка линейно гаснет между startFadeTime и
     finishTime и может смещаться вниз каждый кадр.
====================
*/
typedef struct {
// [EN] material: material (texture/shader) drawn for this blob, owned by declManager (never deleted here); NULL/0 means nothing is drawn or the default sprite material.
// [RU] material: материал (текстура/шейдер), рисуемый для накладки; принадлежит declManager (здесь не удаляется); NULL/0 — ничего не рисуется или используется стандартный материал.
	const idMaterial *	material;
// [EN] x, y: top-left screen position of the blob in HUD pixels; y is increased by driftAmount every rendered frame. w, h: blob width and height in HUD pixels (scaled by g_blobSize and a random factor when created).
// [RU] x, y: позиция левого верхнего угла накладки в пикселях HUD; y каждый отрисованный кадр увеличивается на driftAmount. w, h: ширина и высота накладки в пикселях HUD (масштабируются g_blobSize и случайным множителем при создании).
	float				x, y, w, h;
// [EN] s1, t1: normalized texture coordinates (0..1) of the blob's top-left corner. s2, t2: normalized texture coordinates of its bottom-right corner. Flipping these (e.g. s1=1,s2=0) mirrors the picture for blood-spray drift variants.
// [RU] s1, t1: нормированные текстурные координаты (0..1) левого верхнего угла накладки. s2, t2: нормированные координаты правого нижнего угла. Их перестановка (например, s1=1, s2=0) зеркалит картинку для вариантов стекающих брызг.
	float				s1, t1, s2, t2;
// [EN] finishTime: gameLocal.time in milliseconds when the blob expires; blobs with finishTime <= gameLocal.time are skipped and reused by GetScreenBlob().
// [RU] finishTime: gameLocal.time в миллисекундах, когда накладка исчезает; накладки с finishTime <= gameLocal.time пропускаются и переиспользуются GetScreenBlob().
	int					finishTime;
// [EN] startFadeTime: gameLocal.time in milliseconds when the blob started; alpha fades from 1 to 0 over (finishTime - startFadeTime) milliseconds.
// [RU] startFadeTime: gameLocal.time в миллисекундах, когда накладка появилась; альфа спадает от 1 до 0 за (finishTime - startFadeTime) миллисекунд.
	int					startFadeTime;
// [EN] driftAmount: downward movement in HUD pixels added to y each rendered frame (0 for static damage marks; 0.5..1.0 for blood spray).
// [RU] driftAmount: смещение вниз в пикселях HUD, прибавляемое к y каждый отрисованный кадр (0 для статичных следов; 0.5..1.0 для брызг крови).
	float				driftAmount;
} screenBlob_t;

// [EN] MAX_SCREEN_BLOBS: capacity of idPlayerView::screenBlobs (8 simultaneous overlay blobs). When all slots are busy, GetScreenBlob() reuses the slot with the earliest finishTime.
// [RU] MAX_SCREEN_BLOBS: размер массива screenBlobs в idPlayerView (8 одновременных накладок). Когда все слоты заняты, GetScreenBlob() переиспользует слот с самым ранним finishTime.
#define	MAX_SCREEN_BLOBS	8

/*
====================
[EN] idPlayerView: per-player view-effect controller (a member of idPlayer, not an
     entity). It stores transient screen effects: overlay blobs, head-kick/recoil
     angles, damage double vision timer, full-screen fades and flashes, sound-driven
     shake angles, and material overlays for low health (tunnel vision), armor
     damage pulse, berserk, IR goggles, blood spray, BFG vision and the network
     lagometer. RenderPlayerView() is called by the player each frame to draw the
     first-person view with the right effect mode. Saved/restored in savegames.
[RU] idPlayerView: контроллер экранных эффектов игрока (поле idPlayer, не
     сущность). Хранит временные эффекты: накладки-blob, углы отдачи/удара,
     таймер двойного зрения от урона, полноэкранные затемнения и вспышки, углы
     тряски от звука и материалы-оверлеи для низкого здоровья (туннельное зрение),
     пульса брони, берсерка, ИК-очков, брызг крови, видения BFG и сетевого
     лагометра. RenderPlayerView() вызывается игроком каждый кадр, чтобы нарисовать
     вид от первого лица в нужном режиме. Сохраняется/загружается в сейвах.
====================
*/
class idPlayerView {
public:
/*
====================
[EN] idPlayerView: constructor (PlayerView.cpp). Zeroes screenBlobs and the stored view, sets player = NULL, resolves all effect materials via declManager (dv "_scratch", tunnel, armorViewEffect, berserk, irblend, bloodspray, bfgvision, optional lagometer material), resets timers/colors and calls ClearEffects().
[RU] idPlayerView: конструктор (PlayerView.cpp). Обнуляет screenBlobs и сохранённый view, задаёт player = NULL, находит все материалы эффектов через declManager (dv "_scratch", tunnel, armorViewEffect, berserk, irblend, bloodspray, bfgvision, необязательный материал лагометра), сбрасывает таймеры/цвета и вызывает ClearEffects().
====================
*/
						idPlayerView();

/*
====================
[EN] Save: serializes the view effects into a savegame: all MAX_SCREEN_BLOBS blobs (material and fields), dvFinishTime, dvMaterial, kickFinishTime, kickAngles, bfgVision, tunnel/armor/berserk/irGoggles/bloodSpray/bfg materials, lastDamageTime, fadeColor/fadeToColor/fadeFromColor, fadeRate, fadeTime, shakeAng, the player reference and the stored render view.
     @param savefile [EN] savegame writer supplied by the engine.
     @param savefile [RU] объект записи сохранения, переданный движком.
[RU] Save: записывает эффекты вида в сохранение: все MAX_SCREEN_BLOBS накладок (материал и поля), dvFinishTime, dvMaterial, kickFinishTime, kickAngles, bfgVision, материалы tunnel/armor/berserk/irGoggles/bloodSpray/bfg, lastDamageTime, fadeColor/fadeToColor/fadeFromColor, fadeRate, fadeTime, shakeAng, ссылку на игрока и сохранённый render view.
====================
*/
	void				Save( idSaveGame *savefile ) const;
/*
====================
[EN] Restore: reads all fields written by Save() back from a savegame, including the player object reference and the stored render view.
     @param savefile [EN] savegame reader supplied by the engine.
     @param savefile [RU] объект чтения сохранения, переданный движком.
[RU] Restore: читает обратно из сохранения все поля, записанные Save(), включая ссылку на объект игрока и сохранённый render view.
====================
*/
	void				Restore( idRestoreGame *savefile );

/*
====================
[EN] SetPlayerEntity: tells this view which idPlayer it belongs to (stores the pointer in player). Must be called before rendering effects that dereference player.
     @param playerEnt [EN] owning player entity (may be NULL when detaching).
     @param playerEnt [RU] сущность игрока-владельца (может быть NULL при отвязке).
[RU] SetPlayerEntity: сообщает виду, какому idPlayer он принадлежит (сохраняет указатель в player). Должен вызываться до отрисовки эффектов, разыменовывающих player.
====================
*/
	void				SetPlayerEntity( class idPlayer *playerEnt );

/*
====================
[EN] ClearEffects: drops all transient view effects, e.g. when respawning or loading: moves lastDamageTime, dvFinishTime and kickFinishTime far into the past (now - 99999 ms), expires every screen blob (finishTime = now), cancels any fade (fadeTime = 0) and clears bfgVision.
[RU] ClearEffects: сбрасывает все временные эффекты вида (например, при респавне или загрузке): уводит lastDamageTime, dvFinishTime и kickFinishTime далеко в прошлое (now - 99999 мс), гасит все накладки (finishTime = now), отменяет затемнение (fadeTime = 0) и сбрасывает bfgVision.
====================
*/
	void				ClearEffects( void );

/*
====================
[EN] DamageImpulse: applies view feedback for a hit using the damage definition: starts/extends double vision (dv_time, capped at now+5000 ms), sets head kick angles (kick_time, kick_amplitude) and spawns a screen blob (blob_time, mtr_blob, blob_x/y/width/height) from the oldest slot. Ignored if the previous impulse was less than IMPULSE_DELAY (150 ms) ago; always records lastDamageTime for tunnel-vision accentuation.
     @param localKickDir [EN] direction of the hit force in the player's local coordinate system (x=forward/back, y=side, z=up/down); determines kick pitches/yaw/roll.
     @param localKickDir [RU] направление силы удара в локальной системе игрока (x=вперёд/назад, y=вбок, z=вверх/вниз); определяет наклоны/повороты/крен камеры.
     @param damageDef [EN] damage definition dictionary (spawnargs of the damage entity) with dv_time, kick_time, kick_amplitude, blob_* keys; must not be NULL.
     @param damageDef [RU] словарь описания урона (spawnargs сущности урона) с ключами dv_time, kick_time, kick_amplitude, blob_*; не должен быть NULL.
[RU] DamageImpulse: применяет эффекты вида при попадании по словарю урона: запускает/продлевает двойное зрение (dv_time, не дольше now+5000 мс), задаёт углы отдачи головы (kick_time, kick_amplitude) и создаёт накладку (blob_time, mtr_blob, blob_x/y/width/height) в самом старом слоте. Игнорируется, если с прошлого импульса прошло меньше IMPULSE_DELAY (150 мс); всегда записывает lastDamageTime для усиления туннельного зрения.
====================
*/
	void				DamageImpulse( idVec3 localKickDir, const idDict *damageDef );

/*
====================
[EN] WeaponFireFeedback: applies recoil feedback when a weapon fires. If weaponDef has "recoilTime" and no kick is currently active (kickFinishTime < gameLocal.time), copies "recoilAngles" (default "5 0 0", degrees) into kickAngles and sets kickFinishTime = gameLocal.time + g_kickTime * recoilTime.
     @param weaponDef [EN] weapon definition dictionary containing recoilTime/recoilAngles.
     @param weaponDef [RU] словарь описания оружия с ключами recoilTime/recoilAngles.
[RU] WeaponFireFeedback: применяет отдачу при выстреле. Если в weaponDef задан "recoilTime" и сейчас нет активной отдачи (kickFinishTime < gameLocal.time), копирует "recoilAngles" (по умолчанию "5 0 0", градусы) в kickAngles и задаёт kickFinishTime = gameLocal.time + g_kickTime * recoilTime.
====================
*/
	void				WeaponFireFeedback( const idDict *weaponDef );

/*
====================
[EN] AngleOffset: returns the current camera kick rotation (idAngles in degrees: pitch, yaw, roll) caused by damage or weapon recoil. While gameLocal.time < kickFinishTime it evaluates kickAngles * remaining_time^2 * g_kickAmplitude, clamping each axis to +/-70 degrees; otherwise returns zero angles.
     @return [EN] current kick angles in degrees (all zero when no kick is active).
     @return [RU] текущие углы отдачи в градусах (нули, когда отдачи нет).
[RU] AngleOffset: возвращает текущий угол отдачи камеры (idAngles в градусах: тангаж, рыскание, крен) от урона или выстрела. Пока gameLocal.time < kickFinishTime, вычисляет kickAngles * оставшееся_время^2 * g_kickAmplitude с ограничением каждой оси в +/-70 градусов; иначе возвращает нулевые углы.
====================
*/
	idAngles			AngleOffset( void ) const;			// returns the current kick angle

/*
====================
[EN] ShakeAxis: builds and returns a 3x3 rotation matrix from shakeAng, the random shake angles computed by CalculateShake(). SingleView() multiplies the view axis by this matrix right before rendering.
     @return [EN] rotation matrix representing the current sound-driven view shake.
     @return [RU] матрица поворота, задающая текущую тряску вида от звука.
[RU] ShakeAxis: строит и возвращает матрицу поворота 3x3 из shakeAng — случайных углов тряски, вычисленных CalculateShake(). SingleView() умножает ось вида на эту матрицу прямо перед отрисовкой.
====================
*/
	idMat3				ShakeAxis( void ) const;			// returns the current shake angle

/*
====================
[EN] CalculateShake: updates the view shake angles from sound. Asks gameSoundWorld for the current shake amplitude at the player's first-person view origin at gameLocal.time (it can exceed 1.0 because it sums all audible shake sounds) and fills shakeAng[0..2] with random values in the range (-amplitude..+amplitude).
[RU] CalculateShake: обновляет углы тряски вида по звуку. Запрашивает у gameSoundWorld текущую амплитуду тряски в позиции глаз игрока на gameLocal.time (она может превышать 1.0, так как суммирует все слышимые звуки тряски) и заполняет shakeAng[0..2] случайными значениями в диапазоне (-амплитуда..+амплитуда).
====================
*/
	void				CalculateShake( void );

// [EN] (translation of the existing comment) Original note: this may involve rendering to a texture and displaying that with a warp model or in double vision mode.
// [RU] (перевод существующего комментария) Исходная заметка: это может включать рендер в текстуру и её показ через warp-модель или в режиме двойного зрения.
	// this may involve rendering to a texture and displaying
	// that with a warp model or in double vision mode
/*
====================
[EN] RenderPlayerView: main per-frame entry point called by idPlayer to draw the first-person view. Takes the player's current renderView_t and chooses the rendering path: if g_skipViewEffects is set -> SingleView; else influence material/entity -> InfluenceVision; else active double vision (gameLocal.time < dvFinishTime) -> DoubleVision; else berserk powerup -> BerserkVision; otherwise SingleView. When effects are not skipped it then draws the screen fade (ScreenFade), and in multiplayer clients with net_clientLagOMeter enabled draws the lagometer icon from lagoMaterial.
     @param hud [EN] HUD user interface to draw/redraw on top of the scene (may be NULL; passed through to the selected view method).
     @param hud [RU] интерфейс HUD для отрисовки поверх сцены (может быть NULL; передаётся в выбранный метод вида).
[RU] RenderPlayerView: главная точка входа на кадр, вызываемая idPlayer для отрисовки вида от первого лица. Берёт текущий renderView_t игрока и выбирает режим: если включён g_skipViewEffects -> SingleView; иначе при материале/сущности влияния -> InfluenceVision; иначе при активном двойном зрении (gameLocal.time < dvFinishTime) -> DoubleVision; иначе при активном берсерке -> BerserkVision; иначе SingleView. Если эффекты не пропущены, затем рисуется экранное затемнение (ScreenFade), а у сетевых клиентов с net_clientLagOMeter выводится иконка лагометра из lagoMaterial.
====================
*/
	void				RenderPlayerView( idUserInterface *hud );

/*
====================
[EN] Fade: starts a full-screen color fade overlay. fadeFromColor becomes black with alpha (1 - color.w) when no fade is active, or the current fadeColor when a fade is already running; fadeToColor = color. If time <= 0 the fade is instantaneous (fadeRate = 0, fadeColor = fadeToColor, fadeTime = 0/1); otherwise fadeRate = 1/time and fadeTime = gameLocal.realClientTime + time (milliseconds). ScreenFade() renders the interpolation.
     @param color [EN] target RGBA color of the fade; alpha=1 fully covers the screen, alpha=0 is transparent. Comment in cpp: assumes color.w is 0 or 1.
     @param color [RU] целевой цвет RGBA затемнения; альфа=1 полностью закрывает экран, альфа=0 прозрачен. Комментарий в cpp: предполагается color.w равен 0 или 1.
     @param time [EN] fade duration in milliseconds; <= 0 applies the fade immediately.
     @param time [RU] длительность затемнения в миллисекундах; <= 0 применяет его сразу.
[RU] Fade: запускает полноэкранное затемнение. fadeFromColor становится чёрным с альфой (1 - color.w), если затемнения ещё нет, либо текущим fadeColor, если оно уже идёт; fadeToColor = color. При time <= 0 затемнение мгновенное (fadeRate = 0, fadeColor = fadeToColor, fadeTime = 0/1); иначе fadeRate = 1/time и fadeTime = gameLocal.realClientTime + time (миллисекунды). Интерполяцию рисует ScreenFade().
====================
*/
	void				Fade( idVec4 color, int time );

/*
====================
[EN] Flash: flashes the player view white. Implementation calls Fade(transparent black, time) and then sets fadeFromColor = colorWhite, so the overlay starts white and fades to transparent over time milliseconds. Original-code quirk: the color parameter is not actually used by the implementation; the flash is always white.
     @param color [EN] intended flash color, but ignored by the original implementation (white is used).
     @param color [RU] предполагаемый цвет вспышки, но в оригинальной реализации игнорируется (используется белый).
     @param time [EN] flash duration in milliseconds.
     @param time [RU] длительность вспышки в миллисекундах.
[RU] Flash: даёт белую вспышку вида. Реализация вызывает Fade(прозрачный чёрный, time), затем ставит fadeFromColor = colorWhite, поэтому накладка начинается с белого и гаснет в прозрачный за time миллисекунд. Особенность оригинала: параметр color в реализации фактически не используется — вспышка всегда белая.
====================
*/
	void				Flash( idVec4 color, int time );

/*
====================
[EN] AddBloodSpray: intended to create a blood-spray screen blob lasting duration seconds. Original-code quirk: the whole implementation body is commented out in PlayerView.cpp, so this method does nothing and the duration parameter is unused.
     @param duration [EN] intended lifetime of the blood spray in seconds; unused because the body is commented out.
     @param duration [RU] задуманное время жизни брызг в секундах; не используется, так как тело метода закомментировано.
[RU] AddBloodSpray: задумывался как создание экранной накладки с брызгами крови длительностью duration секунд. Особенность оригинала: всё тело метода в PlayerView.cpp закомментировано, поэтому метод ничего не делает, а параметр duration не используется.
====================
*/
	void				AddBloodSpray( float duration );

// [EN] (translation of the existing comment) Original note: "temp for view testing" (debug/testing helper).
// [RU] (перевод существующего комментария) Исходная заметка: «временно для тестирования вида» (отладочный помощник).
	// temp for view testing
/*
====================
[EN] EnableBFGVision: inline debug/testing setter that switches the BFG vision overlay on or off by writing bfgVision. When true, SingleView() draws bfgMaterial over the whole screen.
     @param b [EN] new value for bfgVision (true = show BFG vision overlay).
     @param b [RU] новое значение bfgVision (true = показывать оверлей видения BFG).
[RU] EnableBFGVision: встроенный отладочный сеттер, включающий/выключающий оверлей видения BFG записью в bfgVision. При true SingleView() рисует bfgMaterial на весь экран.
====================
*/
	void				EnableBFGVision( bool b ) { bfgVision = b; };

private:
/*
====================
[EN] SingleView (private): draws one normal 3D scene. Returns immediately if view is NULL. Places the sound listener at the view pose (using hud location name if hud is given), and if the objective system is open redraws it instead of the scene. Otherwise copies the view, rotates it by ShakeAxis(), renders the world, and (unless spectating, third-person view or skipped effects) draws screen blobs, the HUD via player->DrawHUD, armor pulse, health tunnel vision, berserk fade, BFG vision and the test post-process material.
     @param hud [EN] HUD user interface (used for location string and DrawHUD; may be NULL).
     @param hud [RU] интерфейс HUD (имя локации и DrawHUD; может быть NULL).
     @param view [EN] render view to draw; copied before applying shake, must not be NULL.
     @param view [RU] вид для отрисовки; копируется перед применением тряски, не должен быть NULL.
[RU] SingleView (private): рисует одну обычную 3D-сцену. Сразу выходит при view == NULL. Ставит слушателя звука в позицию вида (с именем локации из hud, если hud задан), а при открытой системе целей перерисовывает её вместо сцены. Иначе копирует вид, поворачивает его на ShakeAxis(), рендерит мир и (если не наблюдатель, не вид третьего лица и эффекты не отключены) рисует накладки-blob, HUD через player->DrawHUD, пульс брони, туннельное зрение по здоровью, затухание берсерка, видение BFG и тестовый пост-процесс материал.
====================
*/
	void				SingleView( idUserInterface *hud, const renderView_t *view );
/*
====================
[EN] DoubleVision (private): renders the scene into a 512x256 texture via CropRenderSize/CaptureRenderToImage("_scratch") and draws it twice shifted horizontally to simulate double vision. If g_doubleVision is disabled it falls back to SingleView. offset is the remaining double-vision time in milliseconds (or an influence offset) used to animate the shift with a sine; berserk mode tints the image red.
     @param hud [EN] HUD passed to SingleView for the captured scene.
     @param hud [RU] HUD, передаваемый в SingleView для захватываемой сцены.
     @param view [EN] render view to draw (may be NULL; SingleView handles NULL by returning).
     @param view [RU] вид для отрисовки (может быть NULL; SingleView в этом случае выходит).
     @param offset [EN] remaining effect time/strength; controls the sine shift amount (scale is capped at 0.5).
     @param offset [RU] оставшееся время/сила эффекта; задаёт амплитуду синусоидального сдвига (scale ограничен 0.5).
[RU] DoubleVision (private): рендерит сцену в текстуру 512x256 через CropRenderSize/CaptureRenderToImage("_scratch") и рисует её дважды со сдвигом по горизонтали, имитируя двойное зрение. Если g_doubleVision выключен, вызывает SingleView. offset — оставшееся время двойного зрения в миллисекундах (или смещение влияния), по нему синусом анимируется сдвиг; в берсерке картинка тонируется в красный.
====================
*/
	void				DoubleVision( idUserInterface *hud, const renderView_t *view, int offset );
/*
====================
[EN] BerserkVision (private): renders the scene to the 512x256 "_scratch" texture via SingleView and displays it full-screen vertically flipped (s=0..1, t=1..0), producing the berserk powerup distortion overlay.
     @param hud [EN] HUD passed to SingleView for the captured scene.
     @param hud [RU] HUD, передаваемый в SingleView для захватываемой сцены.
     @param view [EN] render view to draw.
     @param view [RU] вид для отрисовки.
[RU] BerserkVision (private): рендерит сцену в текстуру "_scratch" 512x256 через SingleView и показывает её на весь экран вертикально перевёрнутой (s=0..1, t=1..0), создавая искажение от силы берсерка.
====================
*/
	void				BerserkVision( idUserInterface *hud, const renderView_t *view );
/*
====================
[EN] InfluenceVision (private): draws the view when an influence artifact/entity affects the player. If the player has an influence material, draws a normal view then overlays that material with alpha based on distance to the influence entity; if there is no influence entity, draws plain SingleView; otherwise uses DoubleVision with an oscillating offset scaled by how close the player is to the entity.
     @param hud [EN] HUD user interface to draw.
     @param hud [RU] интерфейс HUD для отрисовки.
     @param view [EN] render view to draw.
     @param view [RU] вид для отрисовки.
[RU] InfluenceVision (private): рисует вид, когда на игрока действует артефакт/сущность влияния. Если задан материал влияния — рисует обычный вид и накладывает этот материал с альфой по расстоянию до сущности; если сущности влияния нет — обычный SingleView; иначе DoubleVision с колеблющимся смещением, зависящим от близости игрока к сущности.
====================
*/
	void				InfluenceVision( idUserInterface *hud, const renderView_t *view );
/*
====================
[EN] ScreenFade (private): draws the active full-screen fade if fadeTime != 0. Once gameLocal.realClientTime passes fadeTime the color snaps to fadeToColor and the fade ends (fadeTime = 0) when that color is fully transparent; before that it interpolates fadeColor = fadeFromColor * t + fadeToColor * (1 - t). If the resulting alpha is non-zero, fills the screen with a stretched "_white" material tinted by fadeColor.
[RU] ScreenFade (private): рисует активное полноэкранное затемнение, если fadeTime != 0. Когда gameLocal.realClientTime превышает fadeTime, цвет становится fadeToColor, и при полностью прозрачном цвете затемнение завершается (fadeTime = 0); до этого интерполируется fadeColor = fadeFromColor * t + fadeToColor * (1 - t). Если итоговая альфа не ноль, экран заливается растянутым материалом "_white" с оттенком fadeColor.
====================
*/
	void				ScreenFade();

/*
====================
[EN] GetScreenBlob (private): returns a pointer to a reusable screenBlob_t slot — the entry in screenBlobs with the smallest finishTime (the oldest/earliest-expiring blob). Used when creating a new damage or blood overlay.
     @return [EN] pointer into the screenBlobs array (never NULL); caller overwrites its fields.
     @return [RU] указатель внутрь массива screenBlobs (никогда не NULL); вызывающий перезаписывает его поля.
[RU] GetScreenBlob (private): возвращает указатель на переиспользуемый слот screenBlob_t — элемент screenBlobs с наименьшим finishTime (самая старая/раньше всех исчезающая накладка). Используется при создании новой накладки урона или крови.
====================
*/
	screenBlob_t *		GetScreenBlob();

// [EN] screenBlobs: fixed array of MAX_SCREEN_BLOBS (8) overlay blobs (damage marks, blood spray); each is drawn until its finishTime expires, and GetScreenBlob() reuses the slot with the earliest finishTime. Saved/restored for all 8 slots.
// [RU] screenBlobs: фиксированный массив из MAX_SCREEN_BLOBS (8) накладок (следы урона, брызги крови); каждая рисуется до истечения finishTime, а GetScreenBlob() переиспользует слот с самым ранним finishTime. Все 8 слотов сохраняются/загружаются.
	screenBlob_t		screenBlobs[MAX_SCREEN_BLOBS];

// [EN] dvFinishTime: gameLocal.time in milliseconds when the damage double-vision effect ends. While gameLocal.time < dvFinishTime RenderPlayerView() uses DoubleVision(); times far in the past mean inactive. Saved/restored.
// [RU] dvFinishTime: gameLocal.time в миллисекундах, когда заканчивается двойное зрение от урона. Пока gameLocal.time < dvFinishTime, RenderPlayerView() использует DoubleVision(); время далеко в прошлом — эффект неактивен. Сохраняется/загружается.
	int					dvFinishTime;		// double vision will be stopped at this time
// [EN] dvMaterial: material used to draw the captured double-vision / berserk screen image (default "_scratch" from declManager, which owns it). Saved/restored by material reference.
// [RU] dvMaterial: материал для вывода захваченного изображения двойного зрения/берсерка (по умолчанию "_scratch" из declManager, который им владеет). Сохраняется/загружается как ссылка на материал.
	const idMaterial *	dvMaterial;			// material to take the double vision screen shot

// [EN] kickFinishTime: gameLocal.time in milliseconds when the current view kick (damage twitch or weapon recoil) ends; while gameLocal.time < kickFinishTime AngleOffset() returns a decaying kick. Also used to prevent new recoil from shortening an active damage kick. Saved/restored.
// [RU] kickFinishTime: gameLocal.time в миллисекундах, когда заканчивается текущая отдача камеры (от удара или выстрела); пока gameLocal.time < kickFinishTime, AngleOffset() возвращает затухающий угол. Также не даёт новой отдаче укоротить активный ударный эффект. Сохраняется/загружается.
	int					kickFinishTime;		// view kick will be stopped at this time
// [EN] kickAngles: base kick amplitudes in degrees per axis (idAngles: pitch, yaw, roll) set by DamageImpulse() or WeaponFireFeedback() from the damage/weapon definition; scaled by remaining time squared and g_kickAmplitude in AngleOffset(). Saved/restored.
// [RU] kickAngles: базовые амплитуды отдачи в градусах по осям (idAngles: тангаж, рыскание, крен), задаются DamageImpulse() или WeaponFireFeedback() из описания урона/оружия; умножаются на квадрат оставшегося времени и g_kickAmplitude в AngleOffset(). Сохраняется/загружается.
	idAngles			kickAngles;			

// [EN] bfgVision: flag enabling the full-screen BFG vision overlay (bfgMaterial drawn in SingleView() while true). Set by EnableBFGVision() or BFG-related game logic, cleared by ClearEffects(); saved/restored.
// [RU] bfgVision: флаг полноэкранного оверлея видения BFG (bfgMaterial рисуется в SingleView(), пока true). Задаётся EnableBFGVision() или игровой логикой BFG, сбрасывается в ClearEffects(); сохраняется/загружается.
	bool				bfgVision;			// 

// [EN] tunnelMaterial: material for the low-health tunnel vision overlay (loaded from "textures/decals/tunnel"; drawn stretched over the screen with alpha based on health and red channel from lastDamageTime). Owned by declManager; saved/restored.
// [RU] tunnelMaterial: материал оверлея туннельного зрения при низком здоровье (загружается из "textures/decals/tunnel"; рисуется на весь экран с альфой по здоровью и красным каналом из lastDamageTime). Принадлежит declManager; сохраняется/загружается.
	const idMaterial *	tunnelMaterial;		// health tunnel vision
// [EN] armorMaterial: material for the armor damage pulse overlay (loaded from "armorViewEffect"; drawn for 250 ms after player->lastArmorPulse with fading alpha). Owned by declManager; saved/restored.
// [RU] armorMaterial: материал оверлея импульса урона по броне (загружается из "armorViewEffect"; рисуется в течение 250 мс после player->lastArmorPulse с убывающей альфой). Принадлежит declManager; сохраняется/загружается.
	const idMaterial *	armorMaterial;		// armor damage view effect
// [EN] berserkMaterial: material for the berserk powerup overlay (loaded from "textures/decals/berserk"; red-tinted full-screen overlay in SingleView and red tint in DoubleVision while BERSERK is active). Owned by declManager; saved/restored.
// [RU] berserkMaterial: материал оверлея силы берсерка (загружается из "textures/decals/berserk"; красноватый полноэкранный оверлей в SingleView и красный оттенок в DoubleVision при активном BERSERK). Принадлежит declManager; сохраняется/загружается.
	const idMaterial *	berserkMaterial;	// berserk effect
// [EN] irGogglesMaterial: material for the IR goggles effect (loaded from "textures/decals/irblend"). Original-code quirk: in PlayerView.cpp it is only initialized and saved/restored; no rendering code uses it (the blending material would be applied by the player/inventory system elsewhere or was disabled). Owned by declManager; saved/restored.
// [RU] irGogglesMaterial: материал эффекта ИК-очков (загружается из "textures/decals/irblend"). Особенность оригинала: в PlayerView.cpp он только инициализируется и сохраняется/загружается; в отрисовке не используется (материал применяется системой игрока/инвентаря в другом месте либо был отключён). Принадлежит declManager; сохраняется/загружается.
	const idMaterial *	irGogglesMaterial;	// ir effect
// [EN] bloodSprayMaterial: material for the blood-spray overlay (loaded from "textures/decals/bloodspray"). Original-code quirk: AddBloodSpray() body is commented out, so in this build the material is only initialized and saved/restored. Owned by declManager; saved/restored.
// [RU] bloodSprayMaterial: материал оверлея брызг крови (загружается из "textures/decals/bloodspray"). Особенность оригинала: тело AddBloodSpray() закомментировано, поэтому в этой сборке материал только инициализируется и сохраняется/загружается. Принадлежит declManager; сохраняется/загружается.
	const idMaterial *	bloodSprayMaterial; // blood spray
// [EN] bfgMaterial: material for the BFG vision overlay (loaded from "textures/decals/bfgvision"; drawn full-screen in SingleView while bfgVision is true). Owned by declManager; saved/restored.
// [RU] bfgMaterial: материал оверлея видения BFG (загружается из "textures/decals/bfgvision"; рисуется на весь экран в SingleView, пока bfgVision истинно). Принадлежит declManager; сохраняется/загружается.
	const idMaterial *	bfgMaterial;		// when targeted with BFG
// [EN] lagoMaterial: material for the network lagometer icon (looked up by LAGO_MATERIAL without error if missing, so it may be NULL; drawn at screen position 10,380 as a 64x64 icon in multiplayer clients when net_clientLagOMeter is on). Owned by declManager; not saved.
// [RU] lagoMaterial: материал иконки сетевого лагометра (ищется по LAGO_MATERIAL без ошибки при отсутствии, поэтому может быть NULL; рисуется в позиции 10,380 как иконка 64x64 у сетевых клиентов при включённом net_clientLagOMeter). Принадлежит declManager; не сохраняется.
	const idMaterial *	lagoMaterial;		// lagometer drawing
// [EN] lastDamageTime: gameLocal time in seconds (MS2SEC) of the last applied damage impulse, set in DamageImpulse(). Used both to enforce the IMPULSE_DELAY gap between impulses (comparing SEC2MS(lastDamageTime) + 150 ms with gameLocal.time) and as the red tint value to accentuate tunnel vision for a while. Saved/restored.
// [RU] lastDamageTime: игровое время в секундах (MS2SEC) последнего применённого импульса урона, задаётся в DamageImpulse(). Используется и для паузы IMPULSE_DELAY между импульсами (SEC2MS(lastDamageTime) + 150 мс против gameLocal.time), и как красный канал для усиления туннельного зрения. Сохраняется/загружается.
	float				lastDamageTime;		// accentuate the tunnel effect for a while

// [EN] fadeColor: current RGBA color of the full-screen fade overlay, interpolated by ScreenFade() between fadeFromColor and fadeToColor. Saved/restored.
// [RU] fadeColor: текущий RGBA-цвет полноэкранного затемнения, интерполируется в ScreenFade() между fadeFromColor и fadeToColor. Сохраняется/загружается.
	idVec4				fadeColor;			// fade color
// [EN] fadeToColor: target RGBA color of the current fade (e.g. black opaque for level transition). Saved/restored.
// [RU] fadeToColor: целевой RGBA-цвет текущего затемнения (например, непрозрачный чёрный для перехода между уровнями). Сохраняется/загружается.
	idVec4				fadeToColor;		// color to fade to
// [EN] fadeFromColor: starting RGBA color of the current fade (set by Fade()/Flash()). Saved/restored.
// [RU] fadeFromColor: начальный RGBA-цвет текущего затемнения (задаётся Fade()/Flash()). Сохраняется/загружается.
	idVec4				fadeFromColor;		// color to fade from
// [EN] fadeRate: interpolation speed of the current fade, 1.0f / duration_ms (0 for an instantaneous fade). Multiplied by remaining milliseconds in ScreenFade() to get t in 0..1. Saved/restored.
// [RU] fadeRate: скорость интерполяции текущего затемнения, 1.0f / длительность_в_мс (0 для мгновенного). В ScreenFade() умножается на оставшиеся миллисекунды, давая t в 0..1. Сохраняется/загружается.
	float				fadeRate;			// fade rate
// [EN] fadeTime: timestamp in gameLocal.realClientTime milliseconds when the fade completes; 0 means no fade is active. Saved/restored.
// [RU] fadeTime: момент в миллисекундах gameLocal.realClientTime, когда затемнение завершится; 0 — затемнения нет. Сохраняется/загружается.
	int					fadeTime;			// fade time

// [EN] shakeAng: current view shake angles in degrees (pitch, yaw, roll), randomized each update in CalculateShake() in proportion to the sound shake amplitude; ShakeAxis() turns them into a rotation matrix applied in SingleView(). Saved/restored.
// [RU] shakeAng: текущие углы тряски вида в градусах (тангаж, рыскание, крен), случайно задаются в CalculateShake() пропорционально амплитуде звуковой тряски; ShakeAxis() превращает их в матрицу поворота для SingleView(). Сохраняется/загружается.
	idAngles			shakeAng;			// from the sound sources

// [EN] player: owning player entity (raw pointer, not owned), set by SetPlayerEntity(); used for health, powerups, HUD, spectating flag, sound listener position and to get the render view. Saved/restored as an object reference.
// [RU] player: сущность игрока-владельца (сырой указатель, не во владении), задаётся SetPlayerEntity(); используется для здоровья, бонусов, HUD, флага наблюдения, позиции слушателя звука и получения render view. Сохраняется/загружается как ссылка на объект.
	idPlayer *			player;
// [EN] view: stored renderView_t serialized in savegames (zeroed in the constructor and saved/restored). Original-code note: in PlayerView.cpp the drawing methods take a local view pointer from player->GetRenderView(), so this member appears to be legacy state kept only for save compatibility.
// [RU] view: сохранённый renderView_t, сериализуемый в сохранениях (обнуляется в конструкторе и сохраняется/загружается). Замечание об оригинале: в PlayerView.cpp методы отрисовки берут локальный указатель view из player->GetRenderView(), поэтому это поле выглядит устаревшим и хранится только для совместимости сохранений.
	renderView_t		view;
};

#endif /* !__GAME_PLAYERVIEW_H__ */
