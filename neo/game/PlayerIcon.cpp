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
#include "PlayerIcon.h"

/*
===============================================================================

[EN] File overview (PlayerIcon.cpp): implementation of idPlayerIcon (declared in
     PlayerIcon.h) — the small overhead status icon above a multiplayer player's
     head. Shows a 16x16 sprite (render model "_sprite") whose material comes from
     the player's spawnargs ("mtr_icon_lag"/"mtr_icon_chat", default "_default"),
     positioned from the head joint (+16 units up) or an explicit origin and
     oriented along the LOCAL player's render view axis so it faces the viewer.
     The icon entity is created once per type change, updated while the type
     stays the same, and freed when the player is neither lagged nor chatting.
     Terms: sprite = camera-facing textured model here using shaderParms
     SPRITE_WIDTH/HEIGHT; renderEntity = description sent to gameRenderWorld;
     joint = model attachment point; ViewAxis = camera orientation matrix.

[RU] Обзор файла (PlayerIcon.cpp): реализация idPlayerIcon (объявлен в
     PlayerIcon.h) — маленькой статус-иконки над головой игрока в мультиплеере.
     Показывает спрайт 16x16 (модель рендерера "_sprite"), материал которого
     берётся из spawnargs игрока ("mtr_icon_lag"/"mtr_icon_chat", по умолчанию
     "_default"), размещённый по суставу головы (+16 юнитов вверх) или по явной
     точке и ориентированный по оси вида ЛОКАЛЬНОГО игрока, чтобы иконка смотрела
     на наблюдателя. Сущность иконки создаётся один раз при смене типа,
     обновляется при том же типе и освобождается, когда игрок не в лаге и не в
     чате. Термины: спрайт — текстурированная модель, обращённая к камере, здесь
     через shaderParms SPRITE_WIDTH/HEIGHT; renderEntity — описание для
     gameRenderWorld; joint — точка крепления модели; ViewAxis — матрица
     ориентации камеры.

===============================================================================
*/
/*
====================
[EN] iconKeys: file-local static table of spawnarg key names, indexed by playerIconType_t (array length ICON_NONE = 2): iconKeys[ICON_LAG] = "mtr_icon_lag" and iconKeys[ICON_CHAT] = "mtr_icon_chat". CreateIcon(player, type, origin, axis) reads player->spawnArgs.GetString(iconKeys[type], "_default") to get the material name. Indexed only with ICON_LAG/ICON_CHAT (asserted type != ICON_NONE).
[RU] iconKeys: локальная статическая таблица имён spawnarg, индексируемая playerIconType_t (длина массива ICON_NONE = 2): iconKeys[ICON_LAG] = "mtr_icon_lag" и iconKeys[ICON_CHAT] = "mtr_icon_chat". CreateIcon(player, type, origin, axis) читает player->spawnArgs.GetString(iconKeys[type], "_default"), чтобы получить имя материала. Индексируется только ICON_LAG/ICON_CHAT (проверяется assert type != ICON_NONE).
====================
*/
static const char * iconKeys[ ICON_NONE ] = {
	"mtr_icon_lag",
	"mtr_icon_chat"
};

/*
====================
[EN] idPlayerIcon::idPlayerIcon: constructor. Sets iconHandle = -1 (no renderer entity registered yet) and iconType = ICON_NONE (no icon shown).
[RU] idPlayerIcon::idPlayerIcon: конструктор. Ставит iconHandle = -1 (сущность рендерера ещё не зарегистрирована) и iconType = ICON_NONE (иконка не показывается).
====================
*/
/*
===============
idPlayerIcon::idPlayerIcon
===============
*/
idPlayerIcon::idPlayerIcon() {
	iconHandle	= -1;
	iconType	= ICON_NONE;
}

/*
====================
[EN] idPlayerIcon::~idPlayerIcon: destructor. Frees any renderer entity currently used by this icon by calling FreeIcon().
[RU] idPlayerIcon::~idPlayerIcon: деструктор. Освобождает сущность рендерера, используемую иконкой, вызовом FreeIcon().
====================
*/
/*
===============
idPlayerIcon::~idPlayerIcon
===============
*/
idPlayerIcon::~idPlayerIcon() {
	FreeIcon();
}

/*
====================
[EN] idPlayerIcon::Draw (joint overload): draws the icon above a joint of the player's model. If joint == INVALID_JOINT, calls FreeIcon() and returns. Otherwise gets the joint's world transform at gameLocal.time via player->GetJointWorldTransform(joint, gameLocal.time, origin, axis), lifts origin by +16.0 world units along Z (above the head) and calls Draw(player, origin). Original-code note: the local axis filled by GetJointWorldTransform is never used by this path.
     @param player [EN] remote player whose model joint and icon state are used; must not be NULL when joint is valid.
     @param player [RU] удалённый игрок, чей сустав модели и состояние иконки используются; не NULL при корректном joint.
     @param joint [EN] joint handle on the player model (e.g. head joint), or INVALID_JOINT to remove the icon.
     @param joint [RU] дескриптор сустава модели игрока (например, головы) или INVALID_JOINT, чтобы убрать иконку.
[RU] idPlayerIcon::Draw (перегрузка суставом): рисует иконку над суставом модели игрока. Если joint == INVALID_JOINT, вызывает FreeIcon() и выходит. Иначе берёт мировую трансформацию сустава на gameLocal.time через player->GetJointWorldTransform(joint, gameLocal.time, origin, axis), поднимает origin на +16.0 мировых юнитов по Z (над головой) и вызывает Draw(player, origin). Замечание об оригинале: локальная переменная axis, заполненная GetJointWorldTransform, в этом пути не используется.
====================
*/
/*
===============
idPlayerIcon::Draw
===============
*/
void idPlayerIcon::Draw( idPlayer *player, jointHandle_t joint ) {
// [EN] origin: local vector receiving the joint's world-space position in units from GetJointWorldTransform(); then shifted +16.0 along Z to sit above the head and passed to Draw(player, origin).
// [RU] origin: локальный вектор, получающий мировую позицию сустава в юнитах из GetJointWorldTransform(); затем сдвигается на +16.0 по Z, чтобы оказаться над головой, и передаётся в Draw(player, origin).
	idVec3 origin;
// [EN] axis: local matrix receiving the joint's world orientation from GetJointWorldTransform(); original-code quirk: it is never read afterwards (the origin overload of Draw() computes its own axis from the local player's view).
// [RU] axis: локальная матрица, получающая мировую ориентацию сустава из GetJointWorldTransform(); особенность оригинала: далее она не читается (перегрузка Draw() по точке сама вычисляет ось из вида локального игрока).
	idMat3 axis;

// [EN] Branch: INVALID_JOINT (no head joint on this player model / player not rendered) -> FreeIcon() removes any existing icon and returns; otherwise the joint transform is fetched and Draw(player, origin) is called.
// [RU] Ветка: INVALID_JOINT (у модели игрока нет сустава головы / игрок не отрисовывается) -> FreeIcon() убирает существующую иконку и выходит; иначе берётся трансформация сустава и вызывается Draw(player, origin).
	if ( joint == INVALID_JOINT ) {
		FreeIcon();
		return;
	}

// [EN] Joint transform lookup at current game time: player->GetJointWorldTransform(joint, gameLocal.time, origin, axis) computes the animated world pose of the head joint for the remote player.
// [RU] Запрос трансформации сустава на текущее игровое время: player->GetJointWorldTransform(joint, gameLocal.time, origin, axis) вычисляет анимированное мировое положение сустава головы удалённого игрока.
	player->GetJointWorldTransform( joint, gameLocal.time, origin, axis );
// [EN] origin.z += 16.0f: lifts the sprite by 16 world units above the head joint. Original-code note: the magic offset is hard-coded in world units and not tied to the 16-unit SPRITE_HEIGHT shader parameter by name (same number by coincidence/intent).
// [RU] origin.z += 16.0f: поднимает спрайт на 16 мировых юнитов над суставом головы. Замечание об оригинале: смещение жёстко задано в мировых юнитах и не связано по имени с параметром шейдера SPRITE_HEIGHT = 16 (одно и то же число по совпадению/замыслу).
	origin.z += 16.0f;

// [EN] Draw(player, origin): delegates to the origin overload, which decides lag/chat/none using the remote player's flags and orients the sprite along the local player's view axis.
// [RU] Draw(player, origin): передаёт управление перегрузке по точке, которая выбирает лаг/чат/нет по флагам удалённого игрока и ориентирует спрайт по оси вида локального игрока.
	Draw( player, origin );
}

/*
====================
[EN] idPlayerIcon::Draw (origin overload): chooses and draws the icon at a world position. Gets the local player (gameLocal.GetLocalPlayer()); if there is no local player or no local render view, frees the icon and returns (icons only make sense when someone is viewing). Takes axis = localPlayer->GetRenderView()->viewaxis so the sprite faces the local viewer. Then: if player->isLagged, calls CreateIcon(player, ICON_LAG, origin, axis); if that returns false (same type already active) calls UpdateIcon(player, origin, axis). Else if player->isChatting, the same with ICON_CHAT. Else frees the icon. Original-code note: lag has priority over chat; the remote player's own view is not used for orientation.
     @param player [EN] remote player whose isLagged/isChatting flags and spawnargs select the icon and material; must not be NULL.
     @param player [RU] удалённый игрок, чьи флаги isLagged/isChatting и spawnargs выбирают иконку и материал; не должен быть NULL.
     @param origin [EN] world-space position (units) at which the icon sprite should be drawn.
     @param origin [RU] позиция в мировом пространстве (юниты), где рисовать спрайт иконки.
[RU] idPlayerIcon::Draw (перегрузка точкой): выбирает и рисует иконку в мировой позиции. Берёт локального игрока (gameLocal.GetLocalPlayer()); если локального игрока или его вида нет — освобождает иконку и выходит (иконки имеют смысл, только когда есть наблюдатель). Берёт axis = localPlayer->GetRenderView()->viewaxis, чтобы спрайт смотрел на локального наблюдателя. Затем: если player->isLagged — вызывает CreateIcon(player, ICON_LAG, origin, axis); если та вернула false (тот же тип уже активен) — вызывает UpdateIcon(player, origin, axis). Иначе если player->isChatting — то же с ICON_CHAT. Иначе освобождает иконку. Замечание об оригинале: лаг приоритетнее чата; собственная камера удалённого игрока для ориентации не используется.
====================
*/
/*
===============
idPlayerIcon::Draw
===============
*/
void idPlayerIcon::Draw( idPlayer *player, const idVec3 &origin ) {
// [EN] localPlayer: pointer to the player whose screen is being rendered (gameLocal.GetLocalPlayer()); supplies the render view orientation (viewaxis) for the icon. If NULL, or if its GetRenderView() is NULL, the icon is freed because there is no viewer to face.
// [RU] localPlayer: указатель на игрока, чей экран рендерится (gameLocal.GetLocalPlayer()); даёт ориентацию вида (viewaxis) для иконки. Если NULL или GetRenderView() вернул NULL — иконка освобождается, так как нет наблюдателя, на которого смотреть.
	idPlayer *localPlayer = gameLocal.GetLocalPlayer();
// [EN] Branch: no local player or no render view -> FreeIcon() and return; prevents drawing/orienting an icon without a camera.
// [RU] Ветка: нет локального игрока или вида -> FreeIcon() и выход; не даёт рисовать/ориентировать иконку без камеры.
	if ( !localPlayer || !localPlayer->GetRenderView() ) {
		FreeIcon();
		return;
	}

// [EN] axis: orientation matrix taken from the local player's current render view (viewaxis), so the icon sprite faces the local viewer's camera. Passed to CreateIcon()/UpdateIcon().
// [RU] axis: матрица ориентации из текущего вида локального игрока (viewaxis), чтобы спрайт иконки смотрел в камеру локального наблюдателя. Передаётся в CreateIcon()/UpdateIcon().
	idMat3 axis = localPlayer->GetRenderView()->viewaxis;

// [EN] Branch (isLagged): CreateIcon(player, ICON_LAG, origin, axis) returns true when a new renderer entity was created, false when the same icon type was already active; on false UpdateIcon() moves the existing sprite. So CreateIcon doubles as an 'ensure type' check.
// [RU] Ветка (isLagged): CreateIcon(player, ICON_LAG, origin, axis) возвращает true при создании новой сущности рендерера и false, если тот же тип иконки уже активен; при false UpdateIcon() перемещает существующий спрайт. То есть CreateIcon работает и как проверка «нужный ли тип уже стоит».
	if ( player->isLagged ) {
// [EN] (translation of the existing comment) Original comment: "create the icon if necessary, or update if already created".
// [RU] (перевод существующего комментария) Исходный комментарий: «создать иконку при необходимости или обновить, если уже создана».
		// create the icon if necessary, or update if already created
// [EN] Branch (ICON_LAG): !CreateIcon(...) means the lag icon already existed (CreateIcon returned false) -> UpdateIcon(player, origin, axis) refreshes its position/orientation. If CreateIcon returned true, the new entity already has the right origin/axis.
// [RU] Ветка (ICON_LAG): !CreateIcon(...) означает, что иконка лага уже была (CreateIcon вернула false) -> UpdateIcon(player, origin, axis) обновляет её позицию/ориентацию. Если CreateIcon вернула true, у новой сущности уже правильные origin/axis.
		if ( !CreateIcon( player, ICON_LAG, origin, axis ) ) {
			UpdateIcon( player, origin, axis );
		}
// [EN] Branch (isChatting): reached only when the player is not lagged (lag wins). Same ensure/update pattern as above, using ICON_CHAT. Note: the original inline English comment exists only in the lag branch (line 94).
// [RU] Ветка (isChatting): выполняется, только если игрок не в лаге (лаг приоритетнее). Тот же приём «создать или обновить», что и выше, но с ICON_CHAT. Примечание: исходный английский комментарий есть только в ветке лага (строка 94).
	} else if ( player->isChatting ) {
// [EN] Branch (ICON_CHAT): !CreateIcon(player, ICON_CHAT, origin, axis) -> the chat icon already existed, so UpdateIcon() refreshes it; otherwise the newly created entity is ready.
// [RU] Ветка (ICON_CHAT): !CreateIcon(player, ICON_CHAT, origin, axis) -> иконка чата уже была, поэтому UpdateIcon() её обновляет; иначе только что созданная сущность уже готова.
		if ( !CreateIcon( player, ICON_CHAT, origin, axis ) ) {
			UpdateIcon( player, origin, axis );
		}
// [EN] Branch (else): the remote player is neither lagged nor chatting -> FreeIcon() removes the icon from the renderer and resets iconType to ICON_NONE.
// [RU] Ветка (else): удалённый игрок не в лаге и не в чате -> FreeIcon() удаляет иконку из рендерера и сбрасывает iconType в ICON_NONE.
	} else {
		FreeIcon();
	}
}

/*
====================
[EN] idPlayerIcon::FreeIcon: removes the icon entity from the renderer and forgets it. If iconHandle != -1 calls gameRenderWorld->FreeEntityDef(iconHandle) and resets iconHandle to -1; always sets iconType = ICON_NONE. Safe to call repeatedly when no icon exists.
[RU] idPlayerIcon::FreeIcon: удаляет сущность иконки из рендерера и забывает её. Если iconHandle != -1, вызывает gameRenderWorld->FreeEntityDef(iconHandle) и сбрасывает iconHandle в -1; всегда ставит iconType = ICON_NONE. Безопасно вызывать повторно при отсутствии иконки.
====================
*/
/*
===============
idPlayerIcon::FreeIcon
===============
*/
// [EN] Free path: only calls FreeEntityDef when a handle is registered (iconHandle != -1), then marks iconType = ICON_NONE so a later CreateIcon() knows no icon is active.
// [RU] Путь освобождения: вызывает FreeEntityDef только при зарегистрированном дескрипторе (iconHandle != -1), затем помечает iconType = ICON_NONE, чтобы следующий CreateIcon() знал, что активной иконки нет.
void idPlayerIcon::FreeIcon( void ) {
	if ( iconHandle != - 1 ) {
		gameRenderWorld->FreeEntityDef( iconHandle );
		iconHandle = -1;
	}
	iconType = ICON_NONE;
}

/*
====================
[EN] idPlayerIcon::CreateIcon (spawnarg overload): resolves the icon material name from the player's spawnargs and delegates to the explicit-material overload. Asserts type != ICON_NONE. Reads player->spawnArgs.GetString(iconKeys[type], "_default") into local mtr and returns CreateIcon(player, type, mtr, origin, axis).
     @param player [EN] player whose spawnargs are searched for the material name (must not be NULL).
     @param player [RU] игрок, в spawnargs которого ищется имя материала (не NULL).
     @param type [EN] icon type selecting the spawnarg key iconKeys[type] (ICON_LAG or ICON_CHAT; ICON_NONE asserts).
     @param type [RU] тип иконки, выбирающий ключ spawnarg iconKeys[type] (ICON_LAG или ICON_CHAT; ICON_NONE вызывает assert).
     @param origin [EN] world-space sprite position in units.
     @param origin [RU] позиция спрайта в мировом пространстве (юниты).
     @param axis [EN] world-space sprite orientation matrix.
     @param axis [RU] матрица ориентации спрайта в мировом пространстве.
     @return [EN] true if a new icon entity was created, false if this icon type was already active.
     @return [RU] true при создании новой сущности иконки; false, если этот тип иконки уже активен.
[RU] idPlayerIcon::CreateIcon (перегрузка через spawnargs): определяет имя материала иконки из spawnargs игрока и вызывает перегрузку с явным материалом. Проверяет assert type != ICON_NONE. Читает player->spawnArgs.GetString(iconKeys[type], "_default") в локальную mtr и возвращает CreateIcon(player, type, mtr, origin, axis).
====================
*/
/*
===============
idPlayerIcon::CreateIcon
===============
*/
bool idPlayerIcon::CreateIcon( idPlayer *player, playerIconType_t type, const idVec3 &origin, const idMat3 &axis ) {
// [EN] mtr: local const char* material name looked up from spawnarg iconKeys[type] on the player (default "_default" if the key is missing); forwarded to the explicit-material CreateIcon() which resolves it via declManager->FindMaterial().
// [RU] mtr: локальный const char* с именем материала из spawnarg iconKeys[type] игрока (по умолчанию "_default", если ключа нет); передаётся в CreateIcon() с явным материалом, где разрешается через declManager->FindMaterial().
	assert( type != ICON_NONE );
	const char *mtr = player->spawnArgs.GetString( iconKeys[ type ], "_default" );
	return CreateIcon( player, type, mtr, origin, axis );
}

/*
====================
[EN] idPlayerIcon::CreateIcon (material overload): creates the sprite render entity for an icon. Asserts type != ICON_NONE. If type == iconType already, returns false immediately (caller updates the existing icon). Otherwise calls FreeIcon() to drop the old entity, zeroes renderEnt, sets origin and axis, white shaderParms, sprite size 16x16 (SHADERPARM_SPRITE_WIDTH/HEIGHT), hModel = renderModelManager->FindModel("_sprite"), no callback/joints/customSkin, noShadow and noSelfShadow true, customShader = declManager->FindMaterial(mtr), referenceShader 0, and bounds from hModel->Bounds(&renderEnt). Registers the entity with gameRenderWorld->AddEntityDef(&renderEnt), stores the returned iconHandle and iconType = type, returns true. Original-code note: the player parameter is unused in this implementation.
     @param player [EN] player the icon belongs to (not used by this overload in PlayerIcon.cpp).
     @param player [RU] игрок, которому принадлежит иконка (в этой перегрузке PlayerIcon.cpp не используется).
     @param type [EN] icon type to display (ICON_LAG or ICON_CHAT; must not be ICON_NONE).
     @param type [RU] тип отображаемой иконки (ICON_LAG или ICON_CHAT; не должен быть ICON_NONE).
     @param mtr [EN] material name resolved with declManager->FindMaterial(mtr) into renderEnt.customShader.
     @param mtr [RU] имя материала, разрешаемое через declManager->FindMaterial(mtr) в renderEnt.customShader.
     @param origin [EN] world-space sprite position in units.
     @param origin [RU] позиция спрайта в мировом пространстве (юниты).
     @param axis [EN] world-space sprite orientation (3x3 matrix).
     @param axis [RU] ориентация спрайта в мировом пространстве (матрица 3x3).
     @return [EN] true when a new entity was added (and iconType updated), false if this type was already active.
     @return [RU] true при добавлении новой сущности (и обновлении iconType); false, если этот тип уже был активен.
[RU] idPlayerIcon::CreateIcon (перегрузка с материалом): создаёт спрайтовую сущность рендерера для иконки. Проверяет assert type != ICON_NONE. Если type == iconType уже активен, сразу возвращает false (вызывающий обновит существующую иконку). Иначе вызывает FreeIcon() для удаления старой сущности, обнуляет renderEnt, задаёт origin и axis, белые shaderParms, размер спрайта 16x16 (SHADERPARM_SPRITE_WIDTH/HEIGHT), hModel = renderModelManager->FindModel("_sprite"), без callback/суставов/customSkin, noShadow и noSelfShadow true, customShader = declManager->FindMaterial(mtr), referenceShader 0 и габариты из hModel->Bounds(&renderEnt). Регистрирует сущность через gameRenderWorld->AddEntityDef(&renderEnt), сохраняет полученный iconHandle и iconType = type, возвращает true. Замечание об оригинале: параметр player в этой реализации не используется.
====================
*/
/*
===============
idPlayerIcon::CreateIcon
===============
*/
bool idPlayerIcon::CreateIcon( idPlayer *player, playerIconType_t type, const char *mtr, const idVec3 &origin, const idMat3 &axis ) {
// [EN] Branch: assert type != ICON_NONE, then if type == iconType return false (same icon already displayed; Draw() will call UpdateIcon()).
// [RU] Ветка: assert type != ICON_NONE, затем при type == iconType вернуть false (та же иконка уже показана; Draw() вызовет UpdateIcon()).
	assert( type != ICON_NONE );

	if ( type == iconType ) {
		return false;
	}

// [EN] FreeIcon(): removes the previous icon entity (if any) before building the new render entity description; guarantees at most one icon entity per player icon object.
// [RU] FreeIcon(): удаляет предыдущую сущность иконки (если была) перед сборкой нового описания сущности; гарантирует не более одной сущности иконки на объект иконки игрока.
	FreeIcon();

// [EN] renderEnt setup: zeroes the whole renderEntity_t, writes origin/axis, sets shaderParms RED/GREEN/BLUE/ALPHA = 1.0 (white, fully opaque), SPRITE_WIDTH/HEIGHT = 16.0 (sprite size in world units), uses the built-in special model "_sprite", leaves callback=NULL, numJoints=0, joints=NULL, customSkin=0, disables both shadow types, assigns customShader from mtr, referenceShader=0, and computes bounds from the model for culling.
// [RU] Настройка renderEnt: обнуляет весь renderEntity_t, записывает origin/axis, ставит shaderParms RED/GREEN/BLUE/ALPHA = 1.0 (белый, полностью непрозрачный), SPRITE_WIDTH/HEIGHT = 16.0 (размер спрайта в мировых юнитах), использует встроенную спец-модель "_sprite", оставляет callback=NULL, numJoints=0, joints=NULL, customSkin=0, отключает оба вида теней, назначает customShader из mtr, referenceShader=0 и считает габариты модели для отсечения.
	memset( &renderEnt, 0, sizeof( renderEnt ) );
	renderEnt.origin	= origin;
	renderEnt.axis		= axis;
	renderEnt.shaderParms[ SHADERPARM_RED ]				= 1.0f;
	renderEnt.shaderParms[ SHADERPARM_GREEN ]			= 1.0f;
	renderEnt.shaderParms[ SHADERPARM_BLUE ]			= 1.0f;
	renderEnt.shaderParms[ SHADERPARM_ALPHA ]			= 1.0f;
	renderEnt.shaderParms[ SHADERPARM_SPRITE_WIDTH ]	= 16.0f;
	renderEnt.shaderParms[ SHADERPARM_SPRITE_HEIGHT ]	= 16.0f;
// [EN] Special sprite model: renderModelManager->FindModel("_sprite") returns the engine's built-in sprite snapshot model; shaderParms SPRITE_WIDTH/SPRITE_HEIGHT control its on-screen quad size, and customShader supplies the icon texture/material.
// [RU] Специальная модель спрайта: renderModelManager->FindModel("_sprite") возвращает встроенную snapshot-модель спрайта движка; shaderParms SPRITE_WIDTH/SPRITE_HEIGHT задают размер квада, а customShader — текстуру/материал иконки.
	renderEnt.hModel = renderModelManager->FindModel( "_sprite" );
	renderEnt.callback = NULL;
	renderEnt.numJoints = 0;
	renderEnt.joints = NULL;
	renderEnt.customSkin = 0;
	renderEnt.noShadow = true;
	renderEnt.noSelfShadow = true;
// [EN] Material lookup: declManager->FindMaterial(mtr) resolves the icon material by name; the returned idMaterial* is owned by declManager (not freed here) and assigned to renderEnt.customShader.
// [RU] Поиск материала: declManager->FindMaterial(mtr) находит материал иконки по имени; возвращённый idMaterial* принадлежит declManager (здесь не освобождается) и назначается в renderEnt.customShader.
	renderEnt.customShader = declManager->FindMaterial( mtr );
	renderEnt.referenceShader = 0;
	renderEnt.bounds = renderEnt.hModel->Bounds( &renderEnt );

// [EN] Registration: gameRenderWorld->AddEntityDef(&renderEnt) adds the sprite to the renderer and returns the handle stored in iconHandle; iconType is set to the new type so subsequent calls know which icon is active.
// [RU] Регистрация: gameRenderWorld->AddEntityDef(&renderEnt) добавляет спрайт в рендерер и возвращает дескриптор, сохраняемый в iconHandle; iconType ставится в новый тип, чтобы последующие вызовы знали активную иконку.
	iconHandle = gameRenderWorld->AddEntityDef( &renderEnt );
	iconType = type;

	return true;
}

/*
====================
[EN] idPlayerIcon::UpdateIcon: moves and reorients an already-created icon. Asserts iconHandle >= 0, writes origin and axis into renderEnt and sends the updated description to the renderer via gameRenderWorld->UpdateEntityDef(iconHandle, &renderEnt). Original-code note: the player parameter is not used by this implementation.
     @param player [EN] player the icon belongs to (unused in PlayerIcon.cpp).
     @param player [RU] игрок, которому принадлежит иконка (в PlayerIcon.cpp не используется).
     @param origin [EN] new world-space sprite position in units.
     @param origin [RU] новая позиция спрайта в мировом пространстве (юниты).
     @param axis [EN] new world-space sprite orientation matrix.
     @param axis [RU] новая матрица ориентации спрайта в мировом пространстве.
[RU] idPlayerIcon::UpdateIcon: перемещает и разворачивает уже созданную иконку. Проверяет assert iconHandle >= 0, записывает origin и axis в renderEnt и отправляет обновлённое описание в рендерер через gameRenderWorld->UpdateEntityDef(iconHandle, &renderEnt). Замечание об оригинале: параметр player в этой реализации не используется.
====================
*/
/*
===============
idPlayerIcon::UpdateIcon
===============
*/
void idPlayerIcon::UpdateIcon( idPlayer *player, const idVec3 &origin, const idMat3 &axis ) {
// [EN] Update path: assert iconHandle >= 0 enforces that CreateIcon() created an entity first; then renderEnt.origin/axis are replaced and gameRenderWorld->UpdateEntityDef() updates the already registered entity in place.
// [RU] Путь обновления: assert iconHandle >= 0 требует, чтобы CreateIcon() сначала создал сущность; затем заменяются renderEnt.origin/axis и gameRenderWorld->UpdateEntityDef() обновляет уже зарегистрированную сущность на месте.
	assert( iconHandle >= 0 );

	renderEnt.origin = origin;
	renderEnt.axis	= axis;
	gameRenderWorld->UpdateEntityDef( iconHandle, &renderEnt );
}

