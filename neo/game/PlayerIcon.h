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
===============================================================================

[EN] File overview (PlayerIcon.h): declares playerIconType_t and idPlayerIcon, the
     small overhead status icon shown above a player's head in multiplayer (for
     example a lag warning or a chat indicator). Each idPlayer owns one idPlayerIcon
     member; Draw() picks the sprite material from the player's spawnargs, creates
     or updates a renderer entity using the special "_sprite" model, or frees it
     when no icon is needed. Terms: joint = attachment point on a player model;
     renderEntity_t = description of a model presented to the renderer;
     gameRenderWorld = renderer world where entity defs are registered; material
     (shader) = idMaterial owned by declManager; spawnargs = map/entity key/value
     settings copied onto players.

[RU] Обзор файла (PlayerIcon.h): объявляет playerIconType_t и idPlayerIcon —
     маленькую статус-иконку над головой игрока в мультиплеере (например, значок
     лага или индикатор чата). У каждого idPlayer есть один член idPlayerIcon;
     Draw() выбирает материал спрайта из spawnargs игрока, создаёт или обновляет
     сущность рендерера на специальной модели "_sprite" либо освобождает её,
     когда иконка не нужна. Термины: joint — точка крепления на модели игрока;
     renderEntity_t — описание модели для рендерера; gameRenderWorld — мир рендерера,
     где регистрируются описания сущностей; материал (шейдер) — idMaterial из
     declManager; spawnargs — пары «ключ-значение» сущности.

===============================================================================
*/
#ifndef	__PLAYERICON_H__
#define	__PLAYERICON_H__

// [EN] playerIconType_t: selects which overhead icon a player currently shows (ICON_LAG or ICON_CHAT) or that none is shown (ICON_NONE). Values below ICON_NONE index the iconKeys spawnarg-name table in PlayerIcon.cpp, so ICON_NONE also equals the table length.
// [RU] playerIconType_t: выбирает, какую иконку над головой игрок показывает сейчас (ICON_LAG или ICON_CHAT), или что иконки нет (ICON_NONE). Значения меньше ICON_NONE индексируют таблицу имён spawnargs iconKeys в PlayerIcon.cpp, поэтому ICON_NONE также равен длине таблицы.
typedef enum {
// [EN] ICON_LAG (= 0): show the network-lag icon; spawnarg key "mtr_icon_lag" supplies its material name. Selected in Draw() while player->isLagged is true.
// [RU] ICON_LAG (= 0): показывать иконку сетевого лага; ключ spawnarg "mtr_icon_lag" задаёт имя её материала. Выбирается в Draw(), пока player->isLagged истинно.
	ICON_LAG,
// [EN] ICON_CHAT (= 1): show the chat icon; spawnarg key "mtr_icon_chat" supplies its material name. Selected in Draw() while player->isChatting is true (and the player is not lagged).
// [RU] ICON_CHAT (= 1): показывать иконку чата; ключ spawnarg "mtr_icon_chat" задаёт имя её материала. Выбирается в Draw(), пока player->isChatting истинно (и игрок не в лаге).
	ICON_CHAT,
// [EN] ICON_NONE (= 2): no icon is displayed; also the sentinel/count for the two real icon types. Used as the initial iconType and restored by FreeIcon().
// [RU] ICON_NONE (= 2): иконка не отображается; также служебное значение/длина списка для двух реальных типов. Используется как начальный iconType и восстанавливается в FreeIcon().
	ICON_NONE
} playerIconType_t;

/*
====================
[EN] idPlayerIcon: per-player overhead icon controller (owned as a member of idPlayer).
     It maintains at most one renderer entity (sprite model "_sprite", 16x16 units,
     no shadows) positioned above the player's head joint or at a supplied origin,
     using a material chosen from the player's spawnargs. Lifecycle: constructed with
     the player (iconType = ICON_NONE, iconHandle = -1), Draw() creates/updates/frees
     the entity each frame, and the destructor frees it.
[RU] idPlayerIcon: контроллер иконки над головой игрока (член idPlayer).
     Держит не более одной сущности рендерера (спрайт-модель "_sprite", 16x16 юнитов,
     без теней), размещённую над суставом головы игрока или в заданной точке, с
     материалом из spawnargs игрока. Жизненный цикл: создаётся вместе с игроком
     (iconType = ICON_NONE, iconHandle = -1), Draw() каждый кадр создаёт/обновляет/
     освобождает сущность, деструктор освобождает её.
====================
*/
class idPlayerIcon {
public:
	
public:
/*
====================
[EN] idPlayerIcon: constructor (PlayerIcon.cpp). Sets iconHandle = -1 (no renderer entity yet) and iconType = ICON_NONE (no icon shown).
[RU] idPlayerIcon: конструктор (PlayerIcon.cpp). Ставит iconHandle = -1 (сущности рендерера ещё нет) и iconType = ICON_NONE (иконка не показана).
====================
*/
	idPlayerIcon();
/*
====================
[EN] ~idPlayerIcon: destructor. Calls FreeIcon() to remove any renderer entity still registered for this icon.
[RU] ~idPlayerIcon: деструктор. Вызывает FreeIcon(), чтобы удалить сущность рендерера, если она ещё зарегистрирована.
====================
*/
	~idPlayerIcon();

/*
====================
[EN] Draw (joint overload): draws the overhead icon above a joint of the player model. If joint == INVALID_JOINT frees any existing icon and returns. Otherwise fetches the joint's world transform via player->GetJointWorldTransform(joint, gameLocal.time, origin, axis), lifts the result by +16 units along world Z (above the head) and delegates to Draw(player, origin) (the joint axis is computed but not used by this path).
     @param player [EN] remote player whose icon should be shown (its lag/chat flags and spawnargs are used).
     @param player [RU] удалённый игрок, чью иконку нужно показать (используются его флаги lag/chat и spawnargs).
     @param joint [EN] joint handle on the player model to place the icon above, or INVALID_JOINT to hide.
     @param joint [RU] дескриптор сустава на модели игрока для размещения иконки или INVALID_JOINT, чтобы скрыть.
[RU] Draw (перегрузка суставом): рисует иконку над суставом модели игрока. При joint == INVALID_JOINT освобождает иконку и выходит. Иначе получает мировую трансформацию сустава через player->GetJointWorldTransform(joint, gameLocal.time, origin, axis), поднимает результат на +16 юнитов по мировой оси Z (над головой) и вызывает Draw(player, origin) (ось сустава вычисляется, но в этом пути не используется).
====================
*/
	void	Draw( idPlayer *player, jointHandle_t joint );
/*
====================
[EN] Draw (origin overload): chooses the icon state for a player at a given world position. Gets the local player via gameLocal.GetLocalPlayer(); if there is no local player or no render view, calls FreeIcon() and returns. Takes axis = localPlayer->GetRenderView()->viewaxis (so icons face the local viewer). If player->isLagged tries CreateIcon(ICON_LAG,...) and updates it when it already exists; else if player->isChatting the same with ICON_CHAT; otherwise frees the icon.
     @param player [EN] remote player whose lag/chat state selects the icon and whose spawnargs give the material.
     @param player [RU] удалённый игрок, чьи флаги lag/chat выбирают иконку и чьи spawnargs задают материал.
     @param origin [EN] world-space position (units) where the icon sprite is placed (typically head joint + 16).
     @param origin [RU] позиция в мировом пространстве (юниты), куда ставится спрайт иконки (обычно сустав головы + 16).
[RU] Draw (перегрузка точкой): выбирает состояние иконки игрока в заданной мировой позиции. Берёт локального игрока через gameLocal.GetLocalPlayer(); если его или вида нет — вызывает FreeIcon() и выходит. Берёт axis = localPlayer->GetRenderView()->viewaxis (иконка смотрит на локального наблюдателя). Если player->isLagged — пытается CreateIcon(ICON_LAG,...) и обновляет уже созданную; иначе если player->isChatting — то же с ICON_CHAT; иначе освобождает иконку.
====================
*/
	void	Draw( idPlayer *player, const idVec3 &origin );

public:
// [EN] iconType: type of the icon currently displayed (ICON_LAG or ICON_CHAT) or ICON_NONE when no icon is shown. Set when CreateIcon() succeeds and cleared by FreeIcon(); CreateIcon() returns false early if the requested type is already active, letting Draw() switch to UpdateIcon().
// [RU] iconType: тип текущей отображаемой иконки (ICON_LAG или ICON_CHAT) или ICON_NONE, когда иконки нет. Ставится при успешном CreateIcon() и сбрасывается в FreeIcon(); CreateIcon() возвращает false, если запрошенный тип уже активен, и Draw() переходит к UpdateIcon().
	playerIconType_t	iconType;
// [EN] renderEnt: renderEntity_t description of the icon sprite presented to the renderer: origin/axis set from Draw(), hModel = the shared "_sprite" model, customShader = material found from the player's spawnarg, 16x16 sprite size in shaderParms (SPRITE_WIDTH/HEIGHT), white base shaderParms, noShadow/noSelfShadow true, no joints/callback/skin. Reused and updated in place by UpdateIcon().
// [RU] renderEnt: описание renderEntity_t спрайта иконки для рендерера: origin/axis из Draw(), hModel — общая модель "_sprite", customShader — материал из spawnarg игрока, размер спрайта 16x16 в shaderParms (SPRITE_WIDTH/HEIGHT), белые базовые shaderParms, noShadow/noSelfShadow true, без суставов/callback/скина. Переиспользуется и обновляется на месте в UpdateIcon().
	renderEntity_t		renderEnt;
// [EN] iconHandle: renderer handle returned by gameRenderWorld->AddEntityDef(&renderEnt), or -1 when no icon entity is registered. Freed via gameRenderWorld->FreeEntityDef(iconHandle) in FreeIcon(); asserted >= 0 in UpdateIcon().
// [RU] iconHandle: дескриптор рендерера от gameRenderWorld->AddEntityDef(&renderEnt) или -1, когда сущность иконки не зарегистрирована. Освобождается через gameRenderWorld->FreeEntityDef(iconHandle) в FreeIcon(); в UpdateIcon() проверяется assert >= 0.
	qhandle_t			iconHandle;

public:
/*
====================
[EN] FreeIcon: removes the icon from the renderer if registered (iconHandle != -1 -> gameRenderWorld->FreeEntityDef(iconHandle) and iconHandle = -1) and sets iconType = ICON_NONE. Safe to call when no icon exists.
[RU] FreeIcon: удаляет иконку из рендерера, если она зарегистрирована (iconHandle != -1 -> gameRenderWorld->FreeEntityDef(iconHandle) и iconHandle = -1), и ставит iconType = ICON_NONE. Безопасно вызывать при отсутствии иконки.
====================
*/
	void	FreeIcon( void );
/*
====================
[EN] CreateIcon (material parameter overload): creates the renderer sprite for an icon using an explicit material name. Asserts type != ICON_NONE. Resets renderEnt, sets origin/axis, white shaderParms, 16x16 sprite size, hModel = renderModelManager->FindModel("_sprite"), no shadows, customShader = declManager->FindMaterial(mtr), computes bounds from the model, registers it with gameRenderWorld->AddEntityDef(&renderEnt), stores iconHandle and iconType and returns true. If the same iconType is already active returns false without recreating (caller should UpdateIcon). Original-code note: the player parameter is not used in this implementation.
     @param player [EN] player the icon belongs to (unused by this overload in PlayerIcon.cpp).
     @param player [RU] игрок, которому принадлежит иконка (в этой перегрузке PlayerIcon.cpp не используется).
     @param type [EN] icon type to show (ICON_LAG or ICON_CHAT; ICON_NONE asserts).
     @param type [RU] тип показываемой иконки (ICON_LAG или ICON_CHAT; для ICON_NONE срабатывает assert).
     @param mtr [EN] material name passed to declManager->FindMaterial() for customShader.
     @param mtr [RU] имя материала для declManager->FindMaterial() в customShader.
     @param origin [EN] world-space sprite position in units.
     @param origin [RU] позиция спрайта в мировом пространстве (юниты).
     @param axis [EN] world-space sprite orientation (3x3 matrix; usually the local viewer's view axis).
     @param axis [RU] ориентация спрайта в мировом пространстве (матрица 3x3; обычно ось вида локального наблюдателя).
     @return [EN] true if a new icon entity was created, false if this type was already active.
     @return [RU] true, если сущность иконки создана; false, если этот тип уже активен.
[RU] CreateIcon (перегрузка с материалом): создаёт спрайт иконки в рендерере с явным именем материала. Проверяет assert type != ICON_NONE. Сбрасывает renderEnt, задаёт origin/axis, белые shaderParms, размер спрайта 16x16, hModel = renderModelManager->FindModel("_sprite"), без теней, customShader = declManager->FindMaterial(mtr), считает габариты по модели, регистрирует через gameRenderWorld->AddEntityDef(&renderEnt), сохраняет iconHandle и iconType и возвращает true. Если тот же iconType уже активен, возвращает false ничего не пересоздавая (вызывающий должен вызвать UpdateIcon). Замечание об оригинале: параметр player в этой реализации не используется.
====================
*/
	bool	CreateIcon( idPlayer* player, playerIconType_t type, const char *mtr, const idVec3 &origin, const idMat3 &axis );
/*
====================
[EN] CreateIcon (spawnarg material overload): resolves the material name from the player's spawnargs using key iconKeys[type] ("mtr_icon_lag" or "mtr_icon_chat", default "_default"), then delegates to the explicit-material CreateIcon(player, type, mtr, origin, axis). Asserts type != ICON_NONE.
     @param player [EN] player whose spawnargs hold the icon material key; must not be NULL.
     @param player [RU] игрок, в spawnargs которого лежит ключ материала иконки; не должен быть NULL.
     @param type [EN] icon type to show (ICON_LAG or ICON_CHAT; index into iconKeys).
     @param type [RU] тип показываемой иконки (ICON_LAG или ICON_CHAT; индекс в iconKeys).
     @param origin [EN] world-space sprite position in units.
     @param origin [RU] позиция спрайта в мировом пространстве (юниты).
     @param axis [EN] world-space sprite orientation (3x3 matrix).
     @param axis [RU] ориентация спрайта в мировом пространстве (матрица 3x3).
     @return [EN] true if created, false if this icon type was already active.
     @return [RU] true при создании, false если этот тип иконки уже активен.
[RU] CreateIcon (перегрузка с материалом из spawnargs): определяет имя материала из spawnargs игрока по ключу iconKeys[type] ("mtr_icon_lag" или "mtr_icon_chat", по умолчанию "_default"), затем вызывает перегрузку CreateIcon(player, type, mtr, origin, axis). Проверяет assert type != ICON_NONE.
====================
*/
	bool	CreateIcon( idPlayer* player, playerIconType_t type, const idVec3 &origin, const idMat3 &axis );
/*
====================
[EN] UpdateIcon: moves/reorients the existing icon entity: asserts iconHandle >= 0, writes origin and axis into renderEnt and sends it to the renderer with gameRenderWorld->UpdateEntityDef(iconHandle, &renderEnt). Original-code note: the player parameter is not used in PlayerIcon.cpp.
     @param player [EN] player the icon belongs to (unused in the implementation).
     @param player [RU] игрок, которому принадлежит иконка (в реализации не используется).
     @param origin [EN] new world-space sprite position in units.
     @param origin [RU] новая позиция спрайта в мировом пространстве (юниты).
     @param axis [EN] new world-space sprite orientation (3x3 matrix).
     @param axis [RU] новая ориентация спрайта в мировом пространстве (матрица 3x3).
[RU] UpdateIcon: перемещает/поворачивает существующую сущность иконки: проверяет assert iconHandle >= 0, записывает origin и axis в renderEnt и отправляет в рендерер через gameRenderWorld->UpdateEntityDef(iconHandle, &renderEnt). Замечание об оригинале: параметр player в PlayerIcon.cpp не используется.
====================
*/
	void	UpdateIcon( idPlayer* player, const idVec3 &origin, const idMat3 &axis );

};


#endif	/* !_PLAYERICON_H_ */

