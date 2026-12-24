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
[EN] File overview (Player.h): declaration of the single-player/multiplayer
     player entity idPlayer (derived from idActor) and its inventory
     (idInventory), helper structs and script event descriptors. It declares:
       - script/network event definitions (EV_Player_GetButtons/GetMove/
         GetViewAngles/EnableWeapon/DisableWeapon/ExitTeleporter/SelectWeapon,
         EV_SpectatorTouch) and tuning constants (heart-rate/audio values,
         saving-throw interval, async snapshot bit widths, view distances,
         MAX_WEAPONS);
       - HUD helper structs idItemInfo (pickup notification name/icon),
         idObjectiveInfo (objective title/text/screenshot) and
         idLevelTriggerInfo (level + trigger name);
       - powerup item indexes (BERSERK, INVISIBILITY, MEGAHEALTH, ADRENALINE),
         powerup modifier indexes (SPEED, PROJECTILE_DAMAGE, MELEE_DAMAGE,
         MELEE_DISTANCE) and screen/control influence levels (NONE..LEVEL3);
       - idInventory: health/armor/weapons/powerups bitmasks, ammo/clip
         arrays, PDA/email/video/audio-log selection and viewed flags, inventory
         items (idDict list), HUD pickup/objective lists, armor depletion and
         persistent/savegame serialization helpers;
       - idPlayer: input state (usercmd, buttons, view/spawn/cmd angles),
         script-exposed AI_* booleans, inventory, weapon/hud/objective system
         pointers, health/heart-rate/stamina/health-pool state, multiplayer
         (scoreboard/spectate/team/tourney/last-man/aim) fields, respawn and
         teleport state, first-person render view, view/weapon/FOV/focus/GUI/PDA
         methods, damage/teleport/death/gib handling, weapon management,
         snapshot/network serialization, and all public/private gameplay
         helpers plus inline accessors at the end.
     In the game: this is the class of the player-controlled marine - it
     handles movement input, camera/view, weapons and ammo, health/armor/
     powerups, damage/death/respawn, pickups, PDAs/emails/videos/audio logs,
     objectives and HUD, SPD/MP scoreboard/spectating, and scripted sequences.
     Nearly every player-visible gameplay mechanic is routed through it.
[RU] Обзор файла (Player.h): объявление сущности игрока idPlayer (наследник
     idActor) для одиночной и многопользовательской игры, её инвентаря
     (idInventory), вспомогательных структур и дескрипторов скриптовых событий.
     Объявляет:
       - определения скриптовых/сетевых событий (EV_Player_GetButtons/GetMove/
         GetViewAngles/EnableWeapon/DisableWeapon/ExitTeleporter/SelectWeapon,
         EV_SpectatorTouch) и настроечные константы (сердцебиение/звук,
         интервал «спасброса», битовые ширины async-снимков, дистанции вида,
         MAX_WEAPONS);
       - вспомогательные структуры HUD: idItemInfo (имя/иконка уведомления о
         подборе), idObjectiveInfo (заголовок/текст/скриншот цели),
         idLevelTriggerInfo (уровень + имя триггера);
       - индексы powerup-предметов (BERSERK, INVISIBILITY, MEGAHEALTH,
         ADRENALINE), индексы модификаторов (SPEED, PROJECTILE_DAMAGE,
         MELEE_DAMAGE, MELEE_DISTANCE) и уровни влияния на экран/управление
         (NONE..LEVEL3);
       - idInventory: битовые маски здоровья/брони/оружия/powerup'ов, массивы
         патронов/магазинов, выбор и флаги просмотра PDA/писем/видео/аудио-
         логов, предметы инвентаря (список idDict), списки подборов/целей HUD,
         расход брони и сериализация для сохранений/переходов уровней;
       - idPlayer: состояние ввода (usercmd, кнопки, углы вида/спавна/команды),
         скриптовые булевы AI_*, инвентарь, указатели оружия/HUD/системы целей,
         состояние здоровья/пульса/выносливости/пула здоровья, многопользова-
         тельские поля (табло/наблюдение/команда/турнир/last-man/прицел),
         респавн и телепорт, вид от первого лица, методы вида/оружия/FOV/фокуса/
         GUI/PDA, урон/телепорт/смерть/гиббсы, управление оружием, сериализацию
         снимков/сети и все публичные/приватные игровые помощники и inline-
         аксессоры в конце.
     В игре: это класс управляемого игроком морпеха — обрабатывает ввод
     движения, камеру/вид, оружие и патроны, здоровье/броню/powerup'ы, урон/
     смерть/респавн, подборы, PDA/письма/видео/аудио-логи, цели и HUD,
     SPD/MP-табло/наблюдение и скриптовые сцены. Практически вся видимая
     игроку механика проходит через него.
=============================================================================
*/
// [EN] Include guard: prevents multiple inclusion of Player.h in one translation unit. / [RU] Защита от повторного включения Player.h в одном модуле компиляции.
#ifndef __GAME_PLAYER_H__
// [EN] Define the Player.h include guard macro. / [RU] Определить макрос защиты заголовка Player.h.
#define __GAME_PLAYER_H__

// [EN] Existing header comment translation: "Player entity." - title of the player class declaration section below. / [RU] Перевод существующего комментария-заголовка: «Сущность игрока» — название раздела объявления класса игрока ниже.
/*
===============================================================================

	Player entity.

===============================================================================
*/

// [EN] Event EV_Player_GetButtons: returns the player's current button mask (usercmd buttons) to a script. / [RU] Событие EV_Player_GetButtons: возвращает скрипту текущую маску кнопок игрока (кнопки usercmd).
extern const idEventDef EV_Player_GetButtons;
// [EN] Event EV_Player_GetMove: returns the player's current movement input (forward/right/up move values). / [RU] Событие EV_Player_GetMove: возвращает текущий ввод движения игрока (значения forward/right/up move).
extern const idEventDef EV_Player_GetMove;
// [EN] Event EV_Player_GetViewAngles: returns the player's viewAngles vector to a script. / [RU] Событие EV_Player_GetViewAngles: возвращает скрипту вектор viewAngles игрока.
extern const idEventDef EV_Player_GetViewAngles;
// [EN] Event EV_Player_EnableWeapon: allows the player to use/fire weapons again. / [RU] Событие EV_Player_EnableWeapon: снова разрешает игроку использовать/стрелять из оружия.
extern const idEventDef EV_Player_EnableWeapon;
// [EN] Event EV_Player_DisableWeapon: disables weapon selection/firing (e.g. during cinematics). / [RU] Событие EV_Player_DisableWeapon: запрещает выбор/стрельбу из оружия (например, в катсценах).
extern const idEventDef EV_Player_DisableWeapon;
// [EN] Event EV_Player_ExitTeleporter: completes a teleporter trip after the private camera/delay view. / [RU] Событие EV_Player_ExitTeleporter: завершает телепортацию после приватной камеры/задержки.
extern const idEventDef EV_Player_ExitTeleporter;
// [EN] Event EV_Player_SelectWeapon: selects a weapon by name (Event_SelectWeapon). / [RU] Событие EV_Player_SelectWeapon: выбирает оружие по имени (Event_SelectWeapon).
extern const idEventDef EV_Player_SelectWeapon;
// [EN] Event EV_SpectatorTouch: notification when a spectating player touches another entity (used for spectator mode triggers). / [RU] Событие EV_SpectatorTouch: уведомление, когда наблюдающий игрок касается другой сущности (для триггеров режима наблюдения).
extern const idEventDef EV_SpectatorTouch;

// [EN] THIRD_PERSON_FOCUS_DISTANCE: 512 units - distance in front of the view used as the focus point for third-person/focus camera code. / [RU] THIRD_PERSON_FOCUS_DISTANCE: 512 единиц — расстояние перед взглядом для точки фокуса кода третьего лица/фокуса.
const float THIRD_PERSON_FOCUS_DISTANCE	= 512.0f;
// [EN] LAND_DEFLECT_TIME: 150 ms - duration of the downward camera deflection on landing. / [RU] LAND_DEFLECT_TIME: 150 мс — длительность отклонения камеры вниз при приземлении.
const int	LAND_DEFLECT_TIME = 150;
// [EN] LAND_RETURN_TIME: 300 ms - duration for the landing view deflection to return to normal. / [RU] LAND_RETURN_TIME: 300 мс — длительность возврата отклонения вида после приземления.
const int	LAND_RETURN_TIME = 300;
// [EN] FOCUS_TIME: 300 ms - how long player focus remains on a character/entity after looking away. / [RU] FOCUS_TIME: 300 мс — сколько держится фокус игрока на персонаже/сущности после отвода взгляда.
const int	FOCUS_TIME = 300;
// [EN] FOCUS_GUI_TIME: 500 ms - how long GUI/console focus is retained. / [RU] FOCUS_GUI_TIME: 500 мс — сколько удерживается фокус на GUI/консоли.
const int	FOCUS_GUI_TIME = 500;

// [EN] MAX_WEAPONS: 16 - number of weapon slots (bitmask width, clip[] and weapon-def arrays). / [RU] MAX_WEAPONS: 16 — число слотов оружия (ширина битовой маски, размеры clip[] и массивов def_weapon).
const int MAX_WEAPONS = 16;

// [EN] DEAD_HEARTRATE: 0 - heart rate target when dead (original comment: "fall to as you die"). / [RU] DEAD_HEARTRATE: 0 — целевой пульс при смерти (оригинальный комментарий: "fall to as you die").
const int DEAD_HEARTRATE = 0;			// fall to as you die
// [EN] LOWHEALTH_HEARTRATE_ADJ: 20 - additional heart rate when health is low (drives heartbeat sound). / [RU] LOWHEALTH_HEARTRATE_ADJ: 20 — добавка к пульсу при низком здоровье (управляет звуком сердцебиения).
const int LOWHEALTH_HEARTRATE_ADJ = 20; //
// [EN] DYING_HEARTRATE: 30 - heart rate while dying/dead, used for volume calculation (original comment translated). / [RU] DYING_HEARTRATE: 30 — пульс при умирании/смерти, используется для расчёта громкости (перевод оригинального комментария).
const int DYING_HEARTRATE = 30;			// used for volumen calc when dying/dead
// [EN] BASE_HEARTRATE: 70 - default resting heart rate. / [RU] BASE_HEARTRATE: 70 — базовый пульс в покое.
const int BASE_HEARTRATE = 70;			// default
// [EN] ZEROSTAMINA_HEARTRATE: 115 - heart rate when stamina is exhausted (0). / [RU] ZEROSTAMINA_HEARTRATE: 115 — пульс при полностью исчерпанной выносливости (0).
const int ZEROSTAMINA_HEARTRATE = 115;  // no stamina
// [EN] MAX_HEARTRATE: 130 - maximum heart rate (loudest heartbeat/fastest beat). / [RU] MAX_HEARTRATE: 130 — максимальный пульс (самое громкое/частое сердцебиение).
const int MAX_HEARTRATE = 130;			// maximum
// [EN] ZERO_VOLUME: -40 dB - heartbeat volume at zero heart rate. / [RU] ZERO_VOLUME: -40 дБ — громкость сердцебиения при нулевом пульсе.
const int ZERO_VOLUME = -40;			// volume at zero
// [EN] DMG_VOLUME: 5 dB - additional heartbeat volume when taking damage. / [RU] DMG_VOLUME: 5 дБ — добавка громкости сердцебиения при получении урона.
const int DMG_VOLUME = 5;				// volume when taking damage
// [EN] DEATH_VOLUME: 15 dB - heartbeat volume at death. / [RU] DEATH_VOLUME: 15 дБ — громкость сердцебиения при смерти.
const int DEATH_VOLUME = 15;			// volume at death

// [EN] SAVING_THROW_TIME: 5000 ms - minimum interval between "saving throw" automatic melee misses (original comment: "maximum one 'saving throw' every five seconds"). / [RU] SAVING_THROW_TIME: 5000 мс — минимальный интервал между автоматическими промахами-«спасбросами» (оригинальный комментарий: "maximum one 'saving throw' every five seconds").
const int SAVING_THROW_TIME = 5000;		// maximum one "saving throw" every five seconds

// [EN] ASYNC_PLAYER_INV_AMMO_BITS: idMath::BitsForInteger(999) = 9 bits, enough to encode ammo counts 0..999 in async snapshots (original trailing comment translated). / [RU] ASYNC_PLAYER_INV_AMMO_BITS: idMath::BitsForInteger(999) = 9 бит — хватает для кодирования патронов 0..999 в async-снимках (перевод оригинального комментария).
const int ASYNC_PLAYER_INV_AMMO_BITS = idMath::BitsForInteger( 999 );	// 9 bits to cover the range [0, 999]
// [EN] ASYNC_PLAYER_INV_CLIP_BITS: -7 - negative bit count used by idBitMsg::WriteBits for signed clip range [-1, 60] in snapshots (original trailing comment translated). / [RU] ASYNC_PLAYER_INV_CLIP_BITS: -7 — отрицательное число бит для idBitMsg::WriteBits (знаковый диапазон магазина [-1, 60]) в снимках (перевод оригинального комментария).
const int ASYNC_PLAYER_INV_CLIP_BITS = -7;								// -7 bits to cover the range [-1, 60]

/*
====================
[EN] idItemInfo: HUD pickup notification entry - localized display name and the
     icon shader/path shown in the pickup message queue.
[RU] idItemInfo: запись уведомления о подборе для HUD — отображаемое имя и
     иконка (шейдер/путь), показываемые в очереди сообщений о подборе.
====================
*/
struct idItemInfo {
	// [EN] name: display name of the picked-up item/weapon/ammo. / [RU] name: отображаемое имя подобранного предмета/оружия/патронов.
	idStr name;
	// [EN] icon: material/path of the notification icon. / [RU] icon: материал/путь иконки уведомления.
	idStr icon;
};

/*
====================
[EN] idObjectiveInfo: one objective entry shown in the HUD/objective list and
     in the PDA objective screen (title, text description and optional
     screenshot image path).
[RU] idObjectiveInfo: одна запись цели, показываемая в списке целей HUD и на
     экране целей PDA (заголовок, текст описания и необязательный путь
     скриншота).
====================
*/
struct idObjectiveInfo {
	// [EN] title: short objective name (also used by CompleteObjective). / [RU] title: короткое имя цели (используется и в CompleteObjective).
	idStr title;
	// [EN] text: full description shown when the objective is selected/displayed. / [RU] text: полное описание, показываемое при выборе/отображении цели.
	idStr text;
	// [EN] screenshot: optional image/material name shown with the objective. / [RU] screenshot: необязательное имя изображения/материала рядом с целью.
	idStr screenshot;
};

/*
====================
[EN] idLevelTriggerInfo: records a level script trigger that has already been
     fired (level name + trigger name), so level-trigger events are not
     repeated after save/load or revisit.
[RU] idLevelTriggerInfo: запоминает уже сработавший скриптовый триггер уровня
     (имя уровня + имя триггера), чтобы события-триггеры уровня не повторялись
     после сохранения/загрузки или повторного посещения.
====================
*/
struct idLevelTriggerInfo {
	// [EN] levelName: map/level name where the trigger fired. / [RU] levelName: имя карты/уровня, где сработал триггер.
	idStr levelName;
	// [EN] triggerName: script trigger name already executed on that level. / [RU] triggerName: имя уже выполненного скриптового триггера на этом уровне.
	idStr triggerName;
};

// [EN] Existing comment translation: "powerups - the 'type' in item .def must match" - these enum values are the powerup types matched against item entityDef "type" and indexed in inventory.powerups bits/powerupEndTime. / [RU] Перевод существующего комментария: «powerups — значение 'type' в .def предмета должно совпадать» — эти значения перечисления являются типами powerup и индексируют биты inventory.powerups/powerupEndTime.
// powerups - the "type" in item .def must match
/*
====================
[EN] Powerup item types (indexes into powerups bitmask and powerupEndTime):
     BERSERK, INVISIBILITY, MEGAHEALTH, ADRENALINE, plus MAX_POWERUPS sentinel.
[RU] Типы powerup-предметов (индексы в битовой маске powerups и массиве
     powerupEndTime): BERSERK, INVISIBILITY, MEGAHEALTH, ADRENALINE и
     ограничитель MAX_POWERUPS.
====================
*/
enum {
	// [EN] BERSERK: melee damage boost powerup (type 0). / [RU] BERSERK: усиление урона ближнего боя (тип 0).
	BERSERK = 0,
	// [EN] INVISIBILITY: makes the player invisible/harder to see for monsters. / [RU] INVISIBILITY: делает игрока невидимым/менее заметным для монстров.
	INVISIBILITY,
	// [EN] MEGAHEALTH: temporary health/overheal powerup. / [RU] MEGAHEALTH: временное сверхлечение (powerup здоровья).
	MEGAHEALTH,
	// [EN] ADRENALINE: slow-motion/boost powerup (slows time when near death). / [RU] ADRENALINE: powerup замедления/усиления (замедляет время near death).
	ADRENALINE,
	// [EN] MAX_POWERUPS: sentinel count of powerup types. / [RU] MAX_POWERUPS: ограничитель — число типов powerup.
	MAX_POWERUPS
};

// [EN] Existing comment translation: "powerup modifiers" - indexes passed to PowerUpModifier(type) by weapons/combat code. / [RU] Перевод существующего комментария: «модификаторы powerup» — индексы, передаваемые в PowerUpModifier(type) оружейным/боевым кодом.
// powerup modifiers
/*
====================
[EN] Powerup modifier indexes for PowerUpModifier(): SPEED, PROJECTILE_DAMAGE,
     MELEE_DAMAGE, MELEE_DISTANCE.
[RU] Индексы модификаторов powerup для PowerUpModifier(): SPEED,
     PROJECTILE_DAMAGE, MELEE_DAMAGE, MELEE_DISTANCE.
====================
*/
enum {
	// [EN] SPEED: movement speed multiplier (adrenaline/berserk effects). / [RU] SPEED: множитель скорости движения (эффекты адреналина/берсерка).
	SPEED = 0,
	// [EN] PROJECTILE_DAMAGE: multiplier for projectile weapon damage. / [RU] PROJECTILE_DAMAGE: множитель урона снарядного оружия.
	PROJECTILE_DAMAGE,
	// [EN] MELEE_DAMAGE: multiplier for melee damage. / [RU] MELEE_DAMAGE: множитель урона ближнего боя.
	MELEE_DAMAGE,
	// [EN] MELEE_DISTANCE: multiplier for melee reach. / [RU] MELEE_DISTANCE: множитель дальности ближнего боя.
	MELEE_DISTANCE
};

// [EN] Existing comment translation: "influence levels" - scripted levels of control/HUD restriction (SetInfluenceLevel). / [RU] Перевод существующего комментария: «уровни влияния» — сценарные уровни ограничения управления/HUD (SetInfluenceLevel).
// influence levels
/*
====================
[EN] Influence levels set by scripts/cinematics (influenceActive):
     0 none, 1 no gun/HUD, 2 no gun/HUD/movement, 3 slow movement.
[RU] Уровни влияния из скриптов/катсцен (influenceActive): 0 нет, 1 без
     оружия/HUD, 2 без оружия/HUD/движения, 3 замедление движения.
====================
*/
enum {
	// [EN] INFLUENCE_NONE (0): normal play, no restriction (original trailing comment translated). / [RU] INFLUENCE_NONE (0): обычная игра без ограничений (перевод оригинального комментария).
	INFLUENCE_NONE = 0,			// none
	// [EN] INFLUENCE_LEVEL1: hides weapon and HUD (original trailing comment: "no gun or hud"). / [RU] INFLUENCE_LEVEL1: скрывает оружие и HUD (оригинальный комментарий: "no gun or hud").
	INFLUENCE_LEVEL1,			// no gun or hud
	// [EN] INFLUENCE_LEVEL2: hides gun/HUD and blocks player movement (original trailing comment translated). / [RU] INFLUENCE_LEVEL2: скрывает оружие/HUD и блокирует движение игрока (перевод оригинального комментария).
	INFLUENCE_LEVEL2,			// no gun, hud, movement
	// [EN] INFLUENCE_LEVEL3: slows player movement (original trailing comment: "slow player movement"). / [RU] INFLUENCE_LEVEL3: замедляет движение игрока (оригинальный комментарий: "slow player movement").
	INFLUENCE_LEVEL3,			// slow player movement
};

/*
====================
[EN] idInventory: all persistent and run-time inventory/status data of one
     player: max/current health and armor, weapon bitmask, powerup bitmask and
     end times, ammo counts, clip counts, armor depletion parameters, PDA/email/
     video/audio-log collections and viewed flags, generic inventory items
     (idDict list), HUD pickup/objective notification lists and level trigger
     history. Implemented in Player.cpp; Save/Restore serialize it to savegames,
     GetPersistantData/RestoreInventory carry it across level transitions.
[RU] idInventory: все постоянные и текущие данные инвентаря/состояния игрока:
     максимум/текущее здоровье и броня, маска оружия, маска powerup'ов и
     время окончания, патроны, магазины, параметры расхода брони, коллекции
     PDA/писем/видео/аудио-логов и флаги просмотра, общие предметы инвентаря
     (список idDict), списки уведомлений HUD о подборах/целях и история
     триггеров уровней. Реализация в Player.cpp; Save/Restore сериализуют в
     сохранения, GetPersistantData/RestoreInventory переносят между уровнями.
====================
*/
class idInventory {
public:
	// [EN] maxHealth: maximum health the player can reach (from entityDef/items, e.g. 100/125/150). / [RU] maxHealth: максимальное здоровье игрока (из entityDef/предметов, например 100/125/150).
	int						maxHealth;
	// [EN] weapons: bitmask of owned weapon slots (bit w = slot w, up to MAX_WEAPONS). / [RU] weapons: битовая маска принадлежащих слотов оружия (бит w = слот w, до MAX_WEAPONS).
	int						weapons;
	// [EN] powerups: bitmask of active powerups (bits BERSERK..ADRENALINE). / [RU] powerups: битовая маска активных powerup'ов (биты BERSERK..ADRENALINE).
	int						powerups;
	// [EN] armor: current armor points (absorbs part of damage). / [RU] armor: текущие очки брони (поглощает часть урона).
	int						armor;
	// [EN] maxarmor: maximum armor capacity (from armor items/entityDef). / [RU] maxarmor: максимальная ёмкость брони (из предметов брони/entityDef).
	int						maxarmor;
	// [EN] ammo: current ammo count per ammo type (ammo_t indexes, AMMO_NUMTYPES). / [RU] ammo: текущее число патронов по типам (индексы ammo_t, AMMO_NUMTYPES).
	int						ammo[ AMMO_NUMTYPES ];
	// [EN] clip: bullets currently loaded in each weapon's magazine (-1 = full clip on first pickup/level start). / [RU] clip: патроны в магазине каждого оружия (-1 = полный магазин при первом получении/старте уровня).
	int						clip[ MAX_WEAPONS ];
	// [EN] powerupEndTime: gameLocal.time (ms) when each active powerup expires. / [RU] powerupEndTime: время gameLocal.time (мс), когда истекает каждый активный powerup.
	int						powerupEndTime[ MAX_POWERUPS ];

	// [EN] Existing comment translation: "mp" - multiplayer-specific inventory field below. / [RU] Перевод существующего комментария: «mp» — поле инвентаря для мультиплеера ниже.
	// mp
	// [EN] ammoPredictTime: multiplayer ammo prediction timestamp/offset (used to keep predicted shots in sync). / [RU] ammoPredictTime: временная метка/смещение предсказания патронов в мультиплеере (синхронизация предсказанных выстрелов).
	int						ammoPredictTime;

	// [EN] deplete_armor: if nonzero, armor value at which depletion mode was armed (entityDef setting). / [RU] deplete_armor: если не 0 — значение брони, при котором включён режим расхода (настройка entityDef).
	int						deplete_armor;
	// [EN] deplete_rate: rate at which armor/health depletes when depletion mode is active. / [RU] deplete_rate: скорость расхода брони/здоровья в режиме истощения.
	float					deplete_rate;
	// [EN] deplete_ammount: amount subtracted per depletion tick (spelling from original). / [RU] deplete_ammount: величина, вычитаемая за тик истощения (написание из оригинала).
	int						deplete_ammount;
	// [EN] nextArmorDepleteTime: gameLocal.time (ms) of the next armor depletion tick. / [RU] nextArmorDepleteTime: время gameLocal.time (мс) следующего тика расхода брони.
	int						nextArmorDepleteTime;

	// [EN] pdasViewed: 128-bit flags (4 x 32-bit ints) marking which PDAs have been viewed (original trailing comment translated). / [RU] pdasViewed: 128-битные флаги (4 x 32-бит int), отмечающие просмотренные PDA (перевод оригинального комментария).
	int						pdasViewed[4]; // 128 bit flags for indicating if a pda has been viewed

	// [EN] selPDA: index of the currently selected PDA in the PDA list. / [RU] selPDA: индекс выбранного PDA в списке PDA.
	int						selPDA;
	// [EN] selEMail: index of the currently selected email in the PDA email list. / [RU] selEMail: индекс выбранного письма в списке писем PDA.
	int						selEMail;
	// [EN] selVideo: index of the currently selected video in the PDA video list. / [RU] selVideo: индекс выбранного видео в списке видео PDA.
	int						selVideo;
	// [EN] selAudio: index of the currently selected audio log in the PDA audio list. / [RU] selAudio: индекс выбранного аудио-лога в списке аудио PDA.
	int						selAudio;
	// [EN] pdaOpened: true while the PDA screen is open (persistent across level transitions). / [RU] pdaOpened: true пока экран PDA открыт (сохраняется между уровнями).
	bool					pdaOpened;
	// [EN] turkeyScore: flag for the hidden turkey-hunt/score easter egg in PDA/objectives. / [RU] turkeyScore: флаг скрытого пасхального счёта «индейки» в PDA/целях.
	bool					turkeyScore;
	// [EN] items: generic inventory item property dictionaries (keys prefixed inv_), owned and deleted by Clear(). / [RU] items: словари свойств общих предметов инвентаря (ключи с префиксом inv_), принадлежат объекту и удаляются в Clear().
	idList<idDict *>		items;
	// [EN] pdas: list of owned PDA decl names (acquired by the player). / [RU] pdas: список имён полученных игроком деклараций PDA.
	idStrList				pdas;
	// [EN] pdaSecurity: list of security access codes/clearances obtained from PDAs. / [RU] pdaSecurity: список кодов доступа/уровней безопасности, полученных из PDA.
	idStrList				pdaSecurity;
	// [EN] videos: list of owned video log decl names for the PDA. / [RU] videos: список имён полученных видео-логов для PDA.
	idStrList				videos;
	// [EN] emails: list of owned email decl names for the PDA. / [RU] emails: список имён полученных писем для PDA.
	idStrList				emails;

	// [EN] ammoPulse: HUD flag requesting an ammo pickup pulse animation. / [RU] ammoPulse: флаг HUD для анимации пульсации патронов при подборе.
	bool					ammoPulse;
	// [EN] weaponPulse: HUD flag requesting a weapon pickup pulse animation. / [RU] weaponPulse: флаг HUD для анимации пульсации оружия при подборе.
	bool					weaponPulse;
	// [EN] armorPulse: HUD flag requesting an armor pickup pulse animation. / [RU] armorPulse: флаг HUD для анимации пульсации брони при подборе.
	bool					armorPulse;
	// [EN] lastGiveTime: gameLocal.time (ms) when the player last received an item/stat (used to throttle pickup sounds). / [RU] lastGiveTime: время gameLocal.time (мс) последнего получения предмета/стата (ограничение звуков подбора).
	int						lastGiveTime;

	// [EN] levelTriggers: history of already-fired level script triggers (levelName/triggerName) to prevent replay. / [RU] levelTriggers: история уже сработавших скриптовых триггеров уровней (levelName/triggerName) против повтора.
	idList<idLevelTriggerInfo> levelTriggers;

							// [EN] Constructor: initializes everything by calling Clear() (empty inventory, clip entries -1, zero stats). / [RU] Конструктор: инициализирует всё вызовом Clear() (пустой инвентарь, clip = -1, нулевые статы).
							idInventory() { Clear(); }
							// [EN] Destructor: calls Clear(), which deletes owned idDict items. / [RU] Деструктор: вызывает Clear(), удаляя принадлежащие idDict-предметы.
							~idInventory() { Clear(); }

	// save games
	// [EN] Save: serializes the inventory (maxHealth, weapons, powerups, armor, ammo, clip, powerupEndTime, PDA/email/video lists and selection, items, pulses, triggers) to a savegame (original trailing comment translated: "archives object for save game file"). / [RU] Save: сериализует инвентарь (maxHealth, weapons, powerups, armor, ammo, clip, powerupEndTime, списки PDA/писем/видео и выбор, предметы, пульсы, триггеры) в сохранение (перевод комментария: "archives object for save game file").
	void					Save( idSaveGame *savefile ) const;					// archives object for save game file
	// [EN] Restore: reads the fields written by Save() back from a savegame (original trailing comment translated: "unarchives object from save game file"). / [RU] Restore: читает поля, записанные Save(), из сохранения (перевод комментария: "unarchives object from save game file").
	void					Restore( idRestoreGame *savefile );					// unarchives object from save game file

	// [EN] Clear: resets the whole inventory: stats/bitmasks/ammo zeroed, clip entries -1, deletes idDict items, clears PDA/video/email lists, selections, pulses, pickup/objective lists and level triggers. / [RU] Clear: сбрасывает весь инвентарь: статы/битовые маски/патроны в ноль, clip в -1, удаляет idDict-предметы, очищает списки PDA/видео/писем, выбор, пульсы, списки подборов/целей и триггеры уровней.
	void					Clear( void );
	// [EN] GivePowerUp: activates powerup index for msec milliseconds (if msec==0 reads "time" from powerup_*.entityDef and multiplies by 1000); sets bit in powerups and powerupEndTime. / [RU] GivePowerUp: активирует powerup на msec миллисекунд (если msec==0, берёт "time" из powerup_*.entityDef и умножает на 1000); ставит бит в powerups и powerupEndTime.
	void					GivePowerUp( idPlayer *player, int powerup, int msec );
	// [EN] ClearPowerUps: deactivates all powerups (zeroes powerupEndTime array and the powerups bitmask). / [RU] ClearPowerUps: отключает все powerup'ы (обнуляет массив powerupEndTime и маску powerups).
	void					ClearPowerUps( void );
	// [EN] GetPersistantData: writes armor, ammo, inventory items, PDA viewed flags/selection/lists, weapon bits, current weapon and level triggers into a dict carried to the next level (not powerups/maxhealth/clip). / [RU] GetPersistantData: записывает броню, патроны, предметы инвентаря, флаги/выбор/списки PDA, биты оружия, текущее оружие и триггеры уровней в словарь для следующего уровня (без powerup/maxhealth/clip).
	void					GetPersistantData( idDict &dict );
	// [EN] RestoreInventory: clears the inventory and restores persistent values from dict (maxHealth/armor/maxarmor/depletion, ammo, items, PDA/videos/emails/weapons, level triggers); may give the starting weapon depending on skill (nightmare uses weapon_nightmare). / [RU] RestoreInventory: очищает инвентарь и восстанавливает постоянные значения из dict (maxHealth/броня/maxarmor/расход, патроны, предметы, PDA/видео/письма/оружие, триггеры уровней); может выдать стартовое оружие по сложности (nightmare берёт weapon_nightmare).
	void					RestoreInventory( idPlayer *owner, const idDict &dict );
	// [EN] Give: grants a stat/weapon/ammo/armor/powerup from an entityDef statname+value (health, stamina, heartRate, air, armor, weapon, ammo names, item, powerup etc.); updates idealWeapon/HUD and returns true if something was given. / [RU] Give: выдаёт стат/оружие/патроны/броню/powerup по паре statname+value из entityDef (health, stamina, heartRate, air, armor, weapon, имена патронов, предметы, powerup и т.п.); обновляет idealWeapon/HUD и возвращает true, если что-то выдано.
	bool					Give( idPlayer *owner, const idDict &spawnArgs, const char *statname, const char *value, int *idealWeapon, bool updateHud );
	// [EN] Drop: spawns a dropped weapon pickup entity in the world and removes the weapon slot from the inventory (used on death/team switch/force drop). / [RU] Drop: создаёт в мире подобранное выброшенное оружие и удаляет слот оружия из инвентаря (смерть/смена команды/принудительный сброс).
	void					Drop( const idDict &spawnArgs, const char *weapon_classname, int weapon_index );
	// [EN] AmmoIndexForAmmoClass: maps an ammo class name (e.g. "ammo_bullets") to its ammo_t index, or INVALID_AMMO? / [RU] AmmoIndexForAmmoClass: сопоставляет имя класса патронов (например "ammo_bullets") с индексом ammo_t.
	ammo_t					AmmoIndexForAmmoClass( const char *ammo_classname ) const;
	// [EN] MaxAmmoForAmmoClass: returns the max ammo capacity for an ammo class using owner's spawnArgs ("max_ammo_*" or ammo entityDef). / [RU] MaxAmmoForAmmoClass: возвращает максимальный запас для класса патронов по spawnArgs владельца ("max_ammo_*" или entityDef патронов).
	int						MaxAmmoForAmmoClass( idPlayer *owner, const char *ammo_classname ) const;
	// [EN] WeaponIndexForAmmoClass: finds the weapon slot index whose def_weaponN uses the given ammo class name. / [RU] WeaponIndexForAmmoClass: находит индекс слота оружия, чей def_weaponN использует указанный класс патронов.
	int						WeaponIndexForAmmoClass( const idDict & spawnArgs, const char *ammo_classname ) const;
	// [EN] AmmoIndexForWeaponClass: looks up the ammo type and required ammo amount (via ammoRequired out pointer) for a weapon class name; returns ammo_t index. / [RU] AmmoIndexForWeaponClass: находит тип патронов и требуемое количество (через выходной ammoRequired) для класса оружия; возвращает индекс ammo_t.
	ammo_t					AmmoIndexForWeaponClass( const char *weapon_classname, int *ammoRequired );
	// [EN] AmmoPickupNameForIndex: returns the localized pickup display name for an ammo type (for HUD notifications). / [RU] AmmoPickupNameForIndex: возвращает локализованное имя подбора для типа патронов (для уведомлений HUD).
	const char *			AmmoPickupNameForIndex( ammo_t ammonum ) const;
	// [EN] AddPickupName: appends a pickup notification (name+icon) to pickupItemNames for HUD display. / [RU] AddPickupName: добавляет уведомление о подборе (имя+иконка) в pickupItemNames для показа в HUD.
	void					AddPickupName( const char *name, const char *icon );

	// [EN] HasAmmo(type, amount): returns how much ammo of that type is available (or bool-ish count; checks vs amount). / [RU] HasAmmo(type, amount): возвращает доступное количество патронов этого типа (проверка относительно amount).
	int						HasAmmo( ammo_t type, int amount );
	// [EN] UseAmmo: consumes amount of ammo type, clamps at 0 and returns whether enough was available. / [RU] UseAmmo: расходует amount патронов типа, ограничивает нулём и возвращает, хватило ли патронов.
	bool					UseAmmo( ammo_t type, int amount );
	// [EN] HasAmmo(weapon_classname): resolves ammo info for the weapon class first and returns whether the player has ammo to fire it (original trailing comment translated). / [RU] HasAmmo(weapon_classname): сначала находит информацию о патронах класса оружия и возвращает, есть ли у игрока патроны для выстрела (перевод оригинального комментария).
	int						HasAmmo( const char *weapon_classname );			// looks up the ammo information for the weapon class first

	// [EN] UpdateArmor: handles armor depletion mode: periodically reduces armor/health according to deplete_rate/ammount when deplete_armor is configured. / [RU] UpdateArmor: обрабатывает режим расхода брони: периодически уменьшает броню/здоровье по deplete_rate/ammount, если настроен deplete_armor.
	void					UpdateArmor( void );

	// [EN] nextItemPickup: index/time marker for the next pickup notification to display in HUD. / [RU] nextItemPickup: индекс/метка времени следующего уведомления о подборе для HUD.
	int						nextItemPickup;
	// [EN] nextItemNum: running counter of pickup notifications (for HUD sequencing). / [RU] nextItemNum: счётчик уведомлений о подборах (для очереди в HUD).
	int						nextItemNum;
	// [EN] onePickupTime: gameLocal.time (ms) of the current displayed pickup entry. / [RU] onePickupTime: время gameLocal.time (мс) текущей показываемой записи подбора.
	int						onePickupTime;
	// [EN] pickupItemNames: queue of item pickup notifications shown in the HUD. / [RU] pickupItemNames: очередь уведомлений о подобранных предметах, показываемых в HUD.
	idList<idItemInfo>		pickupItemNames;
	// [EN] objectiveNames: list of current objectives displayed by the HUD/PDA. / [RU] objectiveNames: список текущих целей, отображаемых в HUD/PDA.
	idList<idObjectiveInfo>	objectiveNames;
};

/*
====================
[EN] loggedAccel_t: recorded acceleration sample used to smooth/offset weapon
     aiming: timestamp and acceleration direction (scaled larger for running).
[RU] loggedAccel_t: записанная выборка ускорения для сглаживания/смещения
     прицеливания оружия: время и направление ускорения (масштабируется больше
     при беге).
====================
*/
typedef struct {
	// [EN] time: sample time (gameLocal.time / frame). / [RU] time: время выборки (gameLocal.time / кадр).
	int		time;
	// [EN] dir: acceleration vector, scaled larger for running (original trailing comment translated). / [RU] dir: вектор ускорения, сильнее масштабируется при беге (перевод оригинального комментария).
	idVec3	dir;		// scaled larger for running
} loggedAccel_t;

/*
====================
[EN] aasLocation_t: cached AAS navigation location of the player (area number
     and world position) so monsters can track the player in the AAS without
     recomputing every frame.
[RU] aasLocation_t: кэшированная навигационная локация игрока в AAS (номер
     области и мировая позиция), чтобы монстры отслеживали игрока в AAS без
     пересчёта каждый кадр.
====================
*/
typedef struct {
	// [EN] areaNum: AAS area containing the player (0 if none). / [RU] areaNum: AAS-область, содержащая игрока (0 если нет).
	int		areaNum;
	// [EN] pos: world position of the player inside that area. / [RU] pos: мировая позиция игрока внутри этой области.
	idVec3	pos;
} aasLocation_t;

/*
====================
[EN] idPlayer: the player-controlled character entity (derived from idActor).
     One instance exists per client (single player has one local player; in
     multiplayer each client/player slot owns one). It combines:
       - input/movement: usercmd (buttons, move axes, angles, impulse), view/
         spawn/cmd angles, physicsObj (idPhysics_Player), noclip/godmode;
       - presentation: idPlayerView (damage kicks, weapon/effect overlays),
         FOV/zoom/centerView interpolation, view bobbing/footsteps, third-
         person focus and GUI/vehicle/PDA focus;
       - inventory/stats: idInventory (weapons/ammo/armor/PDA/powerups/items),
         health, heart rate/audio heartbeat, stamina, air/oxygen, health pool,
         death skin and gibs;
       - combat: idWeapon entity (raising/lowering/switching/reloading/firing),
         projectiles/hit statistics, damage calc/armor absorption, teleport,
         death/respawn, spectator mode, scoreboard/last-man/tourney MP logic;
       - UI/scripts: hud/objectiveSystem pointers, PDA/emails/videos/audio logs,
         objectives, tips, cursor/GUI mouse routing, AI_* script booleans and
         Player event handlers in Player.cpp.
     In the game: all first-person control, shooting, damage, pickups, HUD/PDA
     and MP respawn/spectating the player sees are implemented here.
[RU] idPlayer: управляемая игроком сущность персонажа (наследник idActor).
     Один экземпляр существует на клиента (в одиночной игре один локальный
     игрок; в мультиплеере — на каждый слот клиента/игрока). Объединяет:
       - ввод/движение: usercmd (кнопки, оси движения, углы, импульс), углы
         вида/спавна/команды, physicsObj (idPhysics_Player), noclip/godmode;
       - представление: idPlayerView (толчки от урона, оверлеи оружия/эффектов),
         интерполяция FOV/зума/centerView, покачивание вида/шаги, фокус на
         третье лицо и фокус на GUI/технику/PDA;
       - инвентарь/статы: idInventory (оружие/патроны/броня/PDA/powerup'ы/
         предметы), здоровье, пульс/звук сердцебиения, выносливость, воздух,
         пул здоровья, предсмертная кожа и гиббсы;
       - бой: сущность idWeapon (подъём/опускание/смена/перезарядка/выстрел),
         статистика снарядов/попаданий, расчёт урона/поглощение бронёй, телепорт,
         смерть/респавн, режим наблюдателя, табло/last-man/турнир в MP;
       - UI/скрипты: указатели hud/objectiveSystem, PDA/письма/видео/аудио-логи,
         цели, подсказки, курсор/маршрутизация мыши GUI, скриптовые булевы AI_* и
         обработчики событий Player в Player.cpp.
     В игре: всё управление от первого лица, стрельба, урон, подборы, HUD/PDA и
     MP-респавн/наблюдение, которые видит игрок, реализованы здесь.
====================
*/
class idPlayer : public idActor {
public:
	/*
	====================
	[EN] idPlayer internal event ids (continuing after idEntity::EVENT_MAXEVENTS):
	     used with PostEventMS/ProcessEvent for delayed player actions.
	[RU] Внутренние id событий idPlayer (продолжая после
	     idEntity::EVENT_MAXEVENTS): используются с PostEventMS/ProcessEvent для
	     отложенных действий игрока.
	====================
	*/
	enum {
		// [EN] EVENT_IMPULSE: processes a player impulse (weapon/cheat/UI impulse) on the next event dispatch. / [RU] EVENT_IMPULSE: обрабатывает импульс игрока (оружие/чит/UI) при следующей обработке событий.
		EVENT_IMPULSE = idEntity::EVENT_MAXEVENTS,
		// [EN] EVENT_EXIT_TELEPORTER: finishes teleporting the player out of the teleporter (after view/delay). / [RU] EVENT_EXIT_TELEPORTER: завершает выход игрока из телепорта (после вида/задержки).
		EVENT_EXIT_TELEPORTER,
		// [EN] EVENT_ABORT_TELEPORTER: cancels an in-progress teleporter sequence. / [RU] EVENT_ABORT_TELEPORTER: отменяет незавершённую последовательность телепорта.
		EVENT_ABORT_TELEPORTER,
		// [EN] EVENT_POWERUP: applies/activates a powerup on the player at event time. / [RU] EVENT_POWERUP: применяет/активирует powerup игрока во время события.
		EVENT_POWERUP,
		// [EN] EVENT_SPECTATE: switches the player into/out of spectator state server-side. / [RU] EVENT_SPECTATE: переключает игрока в режим наблюдателя/из него на сервере.
		EVENT_SPECTATE,
		// [EN] EVENT_MAXEVENTS: sentinel end of idPlayer's private event range. / [RU] EVENT_MAXEVENTS: ограничитель конца приватного диапазона событий idPlayer.
		EVENT_MAXEVENTS
	};

	// [EN] usercmd: this frame's user command (msec, buttons bitmask, angles, forward/right/up move, impulse) from input/local prediction/network; drives movement, view and weapon actions. / [RU] usercmd: команда пользователя на этот кадр (msec, маска кнопок, углы, forward/right/up move, impulse) из ввода/предсказания/сети; управляет движением, видом и оружием.
	usercmd_t				usercmd;

	// [EN] playerView: idPlayerView helper handling camera damage kicks, view effects, weapon fire feedback and screen overlays (original trailing comment: "handles damage kicks and effects"). / [RU] playerView: помощник idPlayerView, обрабатывающий толчки камеры от урона, эффекты вида, отдачу оружия и экранные оверлеи (оригинальный комментарий: "handles damage kicks and effects").
	class idPlayerView		playerView;			// handles damage kicks and effects

	// [EN] noclip: cheat/debug mode allowing the player to fly through walls with no collision. / [RU] noclip: чит/отладочный режим полёта сквозь стены без столкновений.
	bool					noclip;
	// [EN] godmode: cheat/debug flag making the player immune to damage and death. / [RU] godmode: чит/отладочный флаг неуязвимости к урону и смерти.
	bool					godmode;

	// [EN] spawnAnglesSet: false until the first usercmd after spawning, so deltaAngles/spawn orientation are initialized (original trailing comment translated). / [RU] spawnAnglesSet: false до первого usercmd после спавна, чтобы инициализировать deltaAngles/стартовый вид (перевод оригинального комментария).
	bool					spawnAnglesSet;		// on first usercmd, we must set deltaAngles
	// [EN] spawnAngles: initial view angles assigned at spawn, applied on the first command. / [RU] spawnAngles: начальные углы вида при спавне, применяются в первой команде.
	idAngles				spawnAngles;
	// [EN] viewAngles: current player view angles (pitch/yaw/roll; original trailing comment: "player view angles"). / [RU] viewAngles: текущие углы вида игрока (pitch/yaw/roll; оригинальный комментарий: "player view angles").
	idAngles				viewAngles;			// player view angles
	// [EN] cmdAngles: view angles decoded from the current usercmd (original trailing comment: "player cmd angles"). / [RU] cmdAngles: углы вида, декодированные из текущего usercmd (оригинальный комментарий: "player cmd angles").
	idAngles				cmdAngles;			// player cmd angles

	// [EN] buttonMask: this frame's pressed-button bitmask decoded from usercmd (BUTTON_ATTACK, RUN, etc.). / [RU] buttonMask: маска нажатых кнопок этого кадра из usercmd (BUTTON_ATTACK, RUN и т.д.).
	int						buttonMask;
	// [EN] oldButtons: previous frame's buttonMask (edge detection for press/release). / [RU] oldButtons: buttonMask прошлого кадра (определение нажатия/отпускания).
	int						oldButtons;
	// [EN] oldFlags: previous frame's movement/physics flags used to detect transitions (jump/land/crouch/ladder). / [RU] oldFlags: флаги движения/физики прошлого кадра для определения переходов (прыжок/приземление/присед/лестница).
	int						oldFlags;

	// [EN] lastHitTime: gameLocal.time (ms) when a projectile fired by the player last hit a target (original trailing comment translated). / [RU] lastHitTime: gameLocal.time (мс) последнего попадания снаряда игрока в цель (перевод оригинального комментария).
	int						lastHitTime;			// last time projectile fired by player hit target
	// [EN] lastSndHitTime: gameLocal.time of the last multiplayer hit-confirmation sound, throttled separately from lastHitTime (original trailing comment translated). / [RU] lastSndHitTime: gameLocal.time последнего звука подтверждения попадания в MP, ограничивается отдельно от lastHitTime (перевод оригинального комментария).
	int						lastSndHitTime;			// MP hit sound - != lastHitTime because we throttle
	// [EN] lastSavingThrowTime: time of the last "free miss"/saving throw against a lethal blow (original trailing comment: "for the 'free miss' effect"). / [RU] lastSavingThrowTime: время последнего «бесплатного промаха»/спасброса против смертельного удара (оригинальный комментарий: "for the 'free miss' effect").
	int						lastSavingThrowTime;	// for the "free miss" effect

	// [EN] AI_FORWARD: script bool true while the player is moving forward. / [RU] AI_FORWARD: скриптовый bool, true пока игрок движется вперёд.
	idScriptBool			AI_FORWARD;
	// [EN] AI_BACKWARD: script bool true while moving backward. / [RU] AI_BACKWARD: скриптовый bool, true при движении назад.
	idScriptBool			AI_BACKWARD;
	// [EN] AI_STRAFE_LEFT: script bool true while strafing left. / [RU] AI_STRAFE_LEFT: скриптовый bool, true при стрейфе влево.
	idScriptBool			AI_STRAFE_LEFT;
	// [EN] AI_STRAFE_RIGHT: script bool true while strafing right. / [RU] AI_STRAFE_RIGHT: скриптовый bool, true при стрейфе вправо.
	idScriptBool			AI_STRAFE_RIGHT;
	// [EN] AI_ATTACK_HELD: script bool true while the attack button is held. / [RU] AI_ATTACK_HELD: скриптовый bool, true пока зажата кнопка атаки.
	idScriptBool			AI_ATTACK_HELD;
	// [EN] AI_WEAPON_FIRED: script bool set true when the weapon fires (cleared after scripts/StopFiring). / [RU] AI_WEAPON_FIRED: скриптовый bool, ставится true при выстреле (сбрасывается после скриптов/StopFiring).
	idScriptBool			AI_WEAPON_FIRED;
	// [EN] AI_JUMP: script bool true when the player jumped. / [RU] AI_JUMP: скриптовый bool, true когда игрок прыгнул.
	idScriptBool			AI_JUMP;
	// [EN] AI_CROUCH: script bool true while the player is crouched. / [RU] AI_CROUCH: скриптовый bool, true пока игрок присел.
	idScriptBool			AI_CROUCH;
	// [EN] AI_ONGROUND: script bool true while the player is standing on ground. / [RU] AI_ONGROUND: скриптовый bool, true пока игрок на земле.
	idScriptBool			AI_ONGROUND;
	// [EN] AI_ONLADDER: script bool true while on a ladder. / [RU] AI_ONLADDER: скриптовый bool, true пока игрок на лестнице.
	idScriptBool			AI_ONLADDER;
	// [EN] AI_DEAD: script bool true when health <= 0 (dead). / [RU] AI_DEAD: скриптовый bool, true когда health <= 0 (мёртв).
	idScriptBool			AI_DEAD;
	// [EN] AI_RUN: script bool true while running (run button + stamina allows). / [RU] AI_RUN: скриптовый bool, true при беге (кнопка бега + позволяет выносливость).
	idScriptBool			AI_RUN;
	// [EN] AI_PAIN: script bool true when the player takes pain/damage this frame. / [RU] AI_PAIN: скриптовый bool, true при получении боли/урона в этом кадре.
	idScriptBool			AI_PAIN;
	// [EN] AI_HARDLANDING: script bool true on a hard (fall-damage) landing. / [RU] AI_HARDLANDING: скриптовый bool, true при жёстком приземлении (с уроном от падения).
	idScriptBool			AI_HARDLANDING;
	// [EN] AI_SOFTLANDING: script bool true on a soft landing. / [RU] AI_SOFTLANDING: скриптовый bool, true при мягком приземлении.
	idScriptBool			AI_SOFTLANDING;
	// [EN] AI_RELOAD: script bool true while reloading the weapon. / [RU] AI_RELOAD: скриптовый bool, true при перезарядке оружия.
	idScriptBool			AI_RELOAD;
	// [EN] AI_TELEPORT: script bool true while being teleported. / [RU] AI_TELEPORT: скриптовый bool, true во время телепортации.
	idScriptBool			AI_TELEPORT;
	// [EN] AI_TURN_LEFT: script bool true while turning left (e.g. scripted/cinematic control). / [RU] AI_TURN_LEFT: скриптовый bool, true при повороте влево (например сценарное управление).
	idScriptBool			AI_TURN_LEFT;
	// [EN] AI_TURN_RIGHT: script bool true while turning right. / [RU] AI_TURN_RIGHT: скриптовый bool, true при повороте вправо.
	idScriptBool			AI_TURN_RIGHT;

	// [EN] Existing comment translation: "inventory" - the player's idInventory instance below. / [RU] Перевод существующего комментария: «инвентарь» — экземпляр idInventory игрока ниже.
	// inventory
	// [EN] inventory: all weapons/ammo/armor/PDA/powerups/items/stats owned by the player. / [RU] inventory: всё оружие/патроны/броня/PDA/powerup'ы/предметы/статы игрока.
	idInventory				inventory;

	// [EN] weapon: safe pointer to the attached idWeapon entity that handles weapon viewmodel, firing, reload and animation. / [RU] weapon: безопасный указатель на прикреплённую сущность idWeapon (модель оружия, стрельба, перезарядка и анимация).
	idEntityPtr<idWeapon>	weapon;
	// [EN] hud: main HUD/interface pointer (original trailing comment: "MP: is NULL if not local player"). / [RU] hud: указатель на основной HUD/интерфейс (оригинальный комментарий: "MP: is NULL if not local player").
	idUserInterface *		hud;				// MP: is NULL if not local player
	// [EN] objectiveSystem: GUI instance for PDA/objectives screen. / [RU] objectiveSystem: экземпляр GUI экрана PDA/целей.
	idUserInterface *		objectiveSystem;
	// [EN] objectiveSystemOpen: true while the objective/PDA system GUI is open. / [RU] objectiveSystemOpen: true пока открыт GUI системы целей/PDA.
	bool					objectiveSystemOpen;

	// [EN] weapon_soulcube: weapon slot index of the Soul Cube (found by SlotForWeapon, -1 if absent). / [RU] weapon_soulcube: индекс слота оружия Soul Cube (из SlotForWeapon, -1 если нет).
	int						weapon_soulcube;
	// [EN] weapon_pda: weapon slot index used when holding the PDA. / [RU] weapon_pda: индекс слота оружия для удержания PDA.
	int						weapon_pda;
	// [EN] weapon_fists: weapon slot index for fists (used when unarmed/starting weapon). / [RU] weapon_fists: индекс слота оружия «кулаки» (без оружия/стартовое).
	int						weapon_fists;

	// [EN] heartRate: current heart rate value driving heartbeat sound and stamina/low-health feedback. / [RU] heartRate: текущее значение пульса для звука сердцебиения и обратной связи по выносливости/здоровью.
	int						heartRate;
	// [EN] heartInfo: interpolator controlling gradual heart-rate transitions (target/rate). / [RU] heartInfo: интерполятор плавного изменения пульса (цель/скорость).
	idInterpolate<float>	heartInfo;
	// [EN] lastHeartAdjust: gameLocal.time (ms) of the last heart-rate adjustment (throttles heartbeat changes). / [RU] lastHeartAdjust: gameLocal.time (мс) последней корректировки пульса (ограничивает изменения сердцебиения).
	int						lastHeartAdjust;
	// [EN] lastHeartBeat: gameLocal.time (ms) of the last played heartbeat sound. / [RU] lastHeartBeat: gameLocal.time (мс) последнего проигранного удара сердца.
	int						lastHeartBeat;
	// [EN] lastDmgTime: gameLocal.time (ms) when the player last took damage (affects heartbeat/armor pulse/animations). / [RU] lastDmgTime: gameLocal.time (мс) последнего получения урона (влияет на сердцебиение/пульс брони/анимации).
	int						lastDmgTime;
	// [EN] deathClearContentsTime: time when dead player's physics contents/clip are cleared (for ragdoll/teleport?). / [RU] deathClearContentsTime: время, когда у мёртвого игрока очищаются contents/клип физики.
	int						deathClearContentsTime;
	// [EN] doingDeathSkin: true while the death skin/ghostly appearance is being applied. / [RU] doingDeathSkin: true пока применяется предсмертная кожа/облик.
	bool					doingDeathSkin;
	// [EN] lastArmorPulse: lastDmgTime if the player had armor when hit (prevents armor slot pulsing twice; original trailing comment translated). / [RU] lastArmorPulse: lastDmgTime, если при ударе была броня (перевод оригинального комментария).
	int						lastArmorPulse;		// lastDmgTime if we had armor at time of hit
	// [EN] stamina: current stamina 0..100 (drains while sprinting, regenerates when resting). / [RU] stamina: текущая выносливость 0..100 (тратится при беге, восстанавливается в покое).
	float					stamina;
	// [EN] healthPool: accumulated health still to be given to the player over time (original trailing comment translated). / [RU] healthPool: накопленное здоровье, которое ещё будет выдано игроку со временем (перевод оригинального комментария).
	float					healthPool;			// amount of health to give over time
	// [EN] nextHealthPulse: gameLocal.time (ms) of the next health-pool regeneration pulse. / [RU] nextHealthPulse: gameLocal.time (мс) следующего импульса выдачи пула здоровья.
	int						nextHealthPulse;
	// [EN] healthPulse: flag/request for HUD health pulse feedback. / [RU] healthPulse: флаг/запрос пульсации здоровья в HUD.
	bool					healthPulse;
	// [EN] healthTake: true when health is being drained (e.g. hazard/toxin). / [RU] healthTake: true когда здоровье отнимается (например опасность/токсин).
	bool					healthTake;
	// [EN] nextHealthTake: gameLocal.time (ms) of the next health-drain tick. / [RU] nextHealthTake: gameLocal.time (мс) следующего тика отнимания здоровья.
	int						nextHealthTake;


	// [EN] hiddenWeapon: if true the weapon is hidden and cannot fire (noWeapons maps/cinematics; original trailing comment translated). / [RU] hiddenWeapon: если true оружие скрыто и не стреляет (карты noWeapons/катсцены; перевод оригинального комментария).
	bool					hiddenWeapon;		// if the weapon is hidden ( in noWeapons maps )
	// [EN] soulCubeProjectile: safe pointer to the Soul Cube projectile currently fired/returning. / [RU] soulCubeProjectile: безопасный указатель на текущий снаряд Soul Cube.
	idEntityPtr<idProjectile> soulCubeProjectile;

	// [EN] Existing comment translation: "mp stuff" - multiplayer state fields below. / [RU] Перевод существующего комментария: «mp stuff» — поля многопользовательского состояния ниже.
	// mp stuff
	// [EN] colorBarTable: static table of 5 player/scoreboard color-bar colors. / [RU] colorBarTable: статическая таблица из 5 цветов полос игрока/табло.
	static idVec3			colorBarTable[ 5 ];
	// [EN] spectator: entity/client number of the player being spectated, or -1 when not spectating. / [RU] spectator: номер сущности/клиента наблюдаемого игрока или -1 если не наблюдает.
	int						spectator;
	// [EN] colorBar: resolved RGB color used for scoreboard and HUD display (original trailing comment translated). / [RU] colorBar: итоговый RGB-цвет для табло и HUD (перевод оригинального комментария).
	idVec3					colorBar;			// used for scoreboard and hud display
	// [EN] colorBarIndex: index into colorBarTable selected from the player's skin/team (0-4). / [RU] colorBarIndex: индекс в colorBarTable по коже/команде игрока (0-4).
	int						colorBarIndex;
	// [EN] scoreBoardOpen: true while the multiplayer scoreboard is displayed. / [RU] scoreBoardOpen: true пока показано многопользовательское табло.
	bool					scoreBoardOpen;
	// [EN] forceScoreBoard: forces the scoreboard to stay open (e.g. end of match/intermission). / [RU] forceScoreBoard: принудительно держит табло открытым (конец матча/перерыв).
	bool					forceScoreBoard;
	// [EN] forceRespawn: forces this player to respawn (server/MP). / [RU] forceRespawn: принудительный респавн игрока (сервер/MP).
	bool					forceRespawn;
	// [EN] spectating: true while this player is in spectator mode. / [RU] spectating: true пока игрок в режиме наблюдателя.
	bool					spectating;
	// [EN] lastSpectateTeleport: gameLocal.time (ms) of the last spectator teleport/switch. / [RU] lastSpectateTeleport: gameLocal.time (мс) последнего телепорта/переключения наблюдателя.
	int						lastSpectateTeleport;
	// [EN] lastHitToggle: toggles/alternates hit confirmation feedback (MP hit sound/icon). / [RU] lastHitToggle: переключает/чередует обратную связь попадания (MP звук/иконка).
	bool					lastHitToggle;
	// [EN] forcedReady: server/userInfo forced ready state (MP ready-up). / [RU] forcedReady: принудительное состояние готовности (MP ready-up).
	bool					forcedReady;
	// [EN] wantSpectate: userInfo preference requesting spectator mode (original trailing comment translated). / [RU] wantSpectate: предпочтение в userInfo — запрос режима наблюдателя (перевод оригинального комментария).
	bool					wantSpectate;		// from userInfo
	// [EN] weaponGone: forces the weapon to stop firing/being shown (e.g. lost weapon; original trailing comment translated). / [RU] weaponGone: принудительно останавливает стрельбу/показ оружия (потеря оружия; перевод оригинального комментария).
	bool					weaponGone;			// force stop firing
	// [EN] useInitialSpawns: true for the first game spawn after a map restart so initial spawn spots are used (original trailing comment translated). / [RU] useInitialSpawns: true для первого спавна после рестарта карты, чтобы использовались стартовые точки (перевод оригинального комментария).
	bool					useInitialSpawns;	// toggled by a map restart to be active for the first game spawn
	// [EN] latchedTeam: last team value seen so team changes trigger SwitchToTeam (original trailing comment translated). / [RU] latchedTeam: последнее увиденное значение команды, чтобы смена команды вызывала SwitchToTeam (перевод оригинального комментария).
	int						latchedTeam;		// need to track when team gets changed
	// [EN] tourneyRank: tournament queue ranking; higher means more likely to play next (server; original trailing comment translated). / [RU] tourneyRank: рейтинг очереди турнира; выше — вероятнее сыграть следующим (сервер; перевод оригинального комментария).
	int						tourneyRank;		// for tourney cycling - the higher, the more likely to play next - server
	// [EN] tourneyLine: client-side position in the tournament wait line; 0 means no info (original trailing comment translated). / [RU] tourneyLine: позиция клиента в очереди турнира; 0 означает нет информации (перевод оригинального комментария).
	int						tourneyLine;		// client side - our spot in the wait line. 0 means no info.
	// [EN] spawnedTime: gameLocal.time (ms) when the client first entered the game (original trailing comment translated). / [RU] spawnedTime: gameLocal.time (мс) первого входа клиента в игру (перевод оригинального комментария).
	int						spawnedTime;		// when client first enters the game

	// [EN] teleportEntity: while teleporting, the destination entity used for the private camera/exit (original trailing comment translated). / [RU] teleportEntity: во время телепорта — сущность-назначение для приватной камеры/выхода (перевод оригинального комментария).
	idEntityPtr<idEntity>	teleportEntity;		// while being teleported, this is set to the entity we'll use for exit
	// [EN] teleportKiller: entity number of the entity that killed the player at teleporter exit (original trailing comment translated). / [RU] teleportKiller: номер сущности, убившей игрока на выходе из телепорта (перевод оригинального комментария).
	int						teleportKiller;		// entity number of an entity killing us at teleporter exit
	// [EN] lastManOver: Last Man Standing - player can no longer respawn in this round (server only; original trailing comment translated). / [RU] lastManOver: Last Man Standing — игрок больше не может возродиться в раунде (только сервер; перевод оригинального комментария).
	bool					lastManOver;		// can't respawn in last man anymore (srv only)
	// [EN] lastManPlayAgain: LMS - player wants to play again when the end-game delay is cancelled (server only; original trailing comment translated). / [RU] lastManPlayAgain: LMS — игрок хочет сыграть снова, если задержка конца игры отменена (только сервер; перевод оригинального комментария).
	bool					lastManPlayAgain;	// play again when end game delay is cancelled out before expiring (srv only)
	// [EN] lastManPresent: LMS - true if the player was present when the game started (spectators cannot join a running LMS; original trailing comment translated). / [RU] lastManPresent: LMS — true если игрок присутствовал при старте игры (наблюдатели не могут войти в идущий LMS; перевод оригинального комментария).
	bool					lastManPresent;		// true when player was in when game started (spectators can't join a running LMS)
	// [EN] isLagged: replicated server flag - true if packets from this client have not been received recently (original trailing comment translated). / [RU] isLagged: реплицируемый серверный флаг — true если пакеты клиента давно не приходили (перевод оригинального комментария).
	bool					isLagged;			// replicated from server, true if packets haven't been received from client.
	// [EN] isChatting: replicated server flag - true if the player is currently chatting (original trailing comment translated). / [RU] isChatting: реплицируемый серверный флаг — true если игрок сейчас общается в чате (перевод оригинального комментария).
	bool					isChatting;			// replicated from server, true if the player is chatting.

	// [EN] Existing comment translation: "timers" - respawn timing fields below. / [RU] Перевод существующего комментария: «таймеры» — поля времени респавна ниже.
	// timers
	// [EN] minRespawnTime: earliest game time (ms) when the player may respawn (force after g_forcerespawn; original trailing comment translated). / [RU] minRespawnTime: раннее время (мс), когда можно возродиться (принудительно после g_forcerespawn; перевод оригинального комментария).
	int						minRespawnTime;		// can respawn when time > this, force after g_forcerespawn
	// [EN] maxRespawnTime: game time (ms) after which respawn is forced (original trailing comment translated). / [RU] maxRespawnTime: время (мс), после которого респавн принудительный (перевод оригинального комментария).
	int						maxRespawnTime;		// force respawn after this time

	// [EN] Existing comment translation: "the first person view values are always calculated, even if a third person view is used" - first-person origin/axis are kept valid regardless of camera mode. / [RU] Перевод существующего комментария: «значения вида от первого лица вычисляются всегда, даже если используется вид от третьего лица» — origin/axis первого лица поддерживаются актуальными в любом режиме камеры.
	// the first person view values are always calculated, even
	// if a third person view is used
	// [EN] firstPersonViewOrigin: world position of the first-person camera/view for this frame. / [RU] firstPersonViewOrigin: мировая позиция камеры/вида от первого лица в этом кадре.
	idVec3					firstPersonViewOrigin;
	// [EN] firstPersonViewAxis: orientation matrix of the first-person camera/view. / [RU] firstPersonViewAxis: матрица ориентации камеры/вида от первого лица.
	idMat3					firstPersonViewAxis;

	// [EN] dragEntity: helper that lets the player grab and drag physics objects (ragdolls/moveables) in debug/edit or gameplay interaction. / [RU] dragEntity: помощник для захвата и перетаскивания физических объектов игроком (ragdoll/moveables) в отладке/редактировании или игровом взаимодействии.
	idDragEntity			dragEntity;

public:
	// [EN] CLASS_PROTOTYPE(idPlayer): registers the class type/event table for idPlayer and its save/restore/event dispatch. / [RU] CLASS_PROTOTYPE(idPlayer): регистрирует тип класса и таблицу событий для idPlayer, включая сохранение/восстановление и обработку событий.
	CLASS_PROTOTYPE( idPlayer );

							// [EN] Constructor: initializes all player fields (angles, inventory, script bools, pointers, timers, MP state) to safe defaults before Spawn/Init. / [RU] Конструктор: инициализирует все поля игрока (углы, инвентарь, скриптовые bool, указатели, таймеры, MP-состояние) безопасными значениями до Spawn/Init.
							idPlayer();
	// [EN] Virtual destructor: frees owned HUD/objective UI references and player resources. / [RU] Виртуальный деструктор: освобождает принадлежащие ссылки HUD/целей и ресурсы игрока.
	virtual					~idPlayer();

	// [EN] Spawn: initializes the player entity from entityDef/spawnArgs (health/maxhealth, stamina, air, weapon setup, physics, AAS location, HUD, sounds, script variables) when placed in a map. / [RU] Spawn: инициализирует сущность игрока по entityDef/spawnArgs (здоровье/maxhealth, выносливость, воздух, оружие, физика, AAS-локация, HUD, звуки, скриптовые переменные) при размещении на карте.
	void					Spawn( void );
	// [EN] Think: main per-frame player update (input/usercmd, movement, view, weapon/combat, focus/GUI/PDA, powerups, heart rate, air, HUD, MP state); drives all local player control. / [RU] Think: основное покадровое обновление игрока (ввод/usercmd, движение, вид, оружие/бой, фокус/GUI/PDA, powerup'ы, пульс, воздух, HUD, MP-состояние); управляет всем локальным контролем.
	void					Think( void );

	// save games
	// [EN] Save: archives the player state into a savegame (weapon/inventory sub-save, health/armor/stamina/air, view angles, weapon slots, PDA/objective state, timers, MP fields) (original trailing comment translated). / [RU] Save: сохраняет состояние игрока в файл (под-сохранение оружия/инвентаря, здоровье/броня/выносливость/воздух, углы вида, слоты оружия, PDA/цели, таймеры, MP-поля) (перевод оригинального комментария).
	void					Save( idSaveGame *savefile ) const;					// archives object for save game file
	// [EN] Restore: restores the player state from a savegame written by Save() (original trailing comment translated). / [RU] Restore: восстанавливает состояние игрока из сохранения, записанного Save() (перевод оригинального комментария).
	void					Restore( idRestoreGame *savefile );					// unarchives object from save game file

	// [EN] Hide: virtual override hiding the player model/sounds/physics when hidden by scripts/cinematics/teleport. / [RU] Hide: виртуальное переопределение скрытия модели/звуков/физики игрока при скрытии скриптами/катсценами/телепортом.
	virtual void			Hide( void );
	// [EN] Show: virtual override revealing the player again (reverses Hide). / [RU] Show: виртуальное переопределение показа игрока (обратно Hide).
	virtual void			Show( void );

	// [EN] Init: resets runtime player state (flags, weapon indices, view/zoom/interpolation, HUD/objective pointers, timers, focus, MP aim) after spawn/restart. / [RU] Init: сбрасывает текущее состояние игрока (флаги, индексы оружия, вид/зум/интерполяцию, указатели HUD/целей, таймеры, фокус, MP-прицел) после спавна/рестарта.
	void					Init( void );
	// [EN] PrepareForRestart: resets per-life/level state before a map restart (inventory/weapon cleanup, flags) so Restart can respawn cleanly. / [RU] PrepareForRestart: сбрасывает состояние жизни/уровня перед рестартом карты (очистка инвентаря/оружия, флаги), чтобы Restart мог чистого возродить игрока.
	void					PrepareForRestart( void );
	// [EN] Restart: virtual override respawning the player at the start of the current/restarted level with fresh state. / [RU] Restart: виртуальное переопределение возрождения игрока в начале текущего/перезапущенного уровня со свежим состоянием.
	virtual void			Restart( void );
	// [EN] LinkScriptVariables: binds all AI_* idScriptBool members to the player-level script object variables so scripts can query player state. / [RU] LinkScriptVariables: привязывает все idScriptBool AI_* к переменным скриптового объекта игрока, чтобы скрипты могли читать состояние игрока.
	void					LinkScriptVariables( void );
	// [EN] SetupWeaponEntity: creates or clears the attached idWeapon entity, assigns owner, resets currentWeapon, and precaches all def_weaponN weapons. / [RU] SetupWeaponEntity: создаёт или очищает прикреплённую сущность idWeapon, назначает владельца, сбрасывает currentWeapon и кэширует все def_weaponN.
	void					SetupWeaponEntity( void );
	// [EN] SelectInitialSpawnPoint: picks the initial spawn origin/angles (from spawn point entities/team/MP rules). / [RU] SelectInitialSpawnPoint: выбирает начальные origin/углы спавна (из сущностей spawn point/правил команды/MP).
	void					SelectInitialSpawnPoint( idVec3 &origin, idAngles &angles );
	// [EN] SpawnFromSpawnSpot: places the player at a selected spawn spot (single/MP initial spawn) and sets up view. / [RU] SpawnFromSpawnSpot: размещает игрока в выбранной точке спавна (одиночный/MP старт) и настраивает вид.
	void					SpawnFromSpawnSpot( void );
	// [EN] SpawnToPoint: teleports/resets the player to the given spawn origin/angles (used on initial spawn, respawn, level transitions). / [RU] SpawnToPoint: переносит/сбрасывает игрока в заданные origin/углы спавна (старт, респавн, переходы уровней).
	void					SpawnToPoint( const idVec3	&spawn_origin, const idAngles &spawn_angles );
	// [EN] SetClipModel: sets the player's physics clip model/bounds (original trailing comment: spectator mode uses a different bbox size). / [RU] SetClipModel: задаёт клип-модель/габариты физики игрока (оригинальный комментарий: в режиме наблюдателя используется другой размер bbox).
	void					SetClipModel( void );	// spectator mode uses a different bbox size

	// [EN] SavePersistantInfo: copies inventory persistent data plus health/current weapon into gameLocal.persistentPlayerInfo for level transitions (single player). / [RU] SavePersistantInfo: копирует постоянные данные инвентаря плюс здоровье/текущее оружие в gameLocal.persistentPlayerInfo для переходов между уровнями (одиночная игра).
	void					SavePersistantInfo( void );
	// [EN] RestorePersistantInfo: reloads persistent inventory/health/weapon from gameLocal.persistentPlayerInfo when entering the next level (clears it in MP). / [RU] RestorePersistantInfo: загружает постоянный инвентарь/здоровье/оружие из gameLocal.persistentPlayerInfo при входе на следующий уровень (в MP очищает).
	void					RestorePersistantInfo( void );
	// [EN] SetLevelTrigger: records that a named level trigger has fired (levelName/triggerName) to avoid replaying it; returns? / [RU] SetLevelTrigger: запоминает срабатывание именованного триггера уровня (levelName/triggerName), чтобы не повторять его.
	void					SetLevelTrigger( const char *levelName, const char *triggerName );

	// [EN] UserInfoChanged: handles a client userInfo change (name/skin/team/model/ready/spectate); can modify userInfo (canModify) and reapplies skin/team setup; returns true if accepted/changed. / [RU] UserInfoChanged: обрабатывает изменение userInfo клиента (имя/кожа/команда/модель/готовность/наблюдение); может менять userInfo (canModify) и заново применяет кожу/команду; возвращает true при принятии/изменении.
	bool					UserInfoChanged( bool canModify );
	// [EN] GetUserInfo: returns pointer to gameLocal.userInfo[entityNumber] (name, skin, team, ready, ui_* settings). / [RU] GetUserInfo: возвращает указатель на gameLocal.userInfo[entityNumber] (имя, кожа, команда, готовность, настройки ui_*).
	idDict *				GetUserInfo( void );
	// [EN] BalanceTDM: auto-balances teams in Team Deathmatch by moving/swapping players if needed; returns true if changed. / [RU] BalanceTDM: автоматически балансирует команды в Team Deathmatch, перемещая/меняя игроков при необходимости; возвращает true при изменении.
	bool					BalanceTDM( void );

	// [EN] CacheWeapons: for every owned weapon bit in inventory.weapons, precaches its entityDef weapon and removes bits for missing def_weaponN entries. / [RU] CacheWeapons: для каждого принадлежащего бита оружия в inventory.weapons кэширует его entityDef и снимает биты для отсутствующих def_weaponN.
	void					CacheWeapons( void );

	// [EN] EnterCinematic: switches the player into cinematic mode (disables weapon/control effects, sets view/focus rules, saves state). / [RU] EnterCinematic: переключает игрока в режим катсцены (отключает оружие/часть управления, задаёт правила вида/фокуса, сохраняет состояние).
	void					EnterCinematic( void );
	// [EN] ExitCinematic: restores normal player control/weapon/HUD after a cinematic. / [RU] ExitCinematic: возвращает обычное управление/оружие/HUD после катсцены.
	void					ExitCinematic( void );
	// [EN] HandleESC: processes the Escape key/menu request (opens/closes menu or cancels GUI/PDA/cinematic); returns true if handled. / [RU] HandleESC: обрабатывает нажатие Escape/меню (открывает/закрывает меню или отменяет GUI/PDA/катсцену); возвращает true если обработано.
	bool					HandleESC( void );
	// [EN] SkipCinematic: lets the player skip/cancel the current in-game cinematic via attack/use; returns true if skipped. / [RU] SkipCinematic: позволяет игроку пропустить/отменить текущую катсцену атакой/использованием; возвращает true при пропуске.
	bool					SkipCinematic( void );

	// [EN] UpdateConditions: derives AI_* script booleans each frame from movement/velocity/usercmd/health (forward/back/strafe/run/dead, etc.). / [RU] UpdateConditions: каждый кадр вычисляет скриптовые булевы AI_* из движения/скорости/usercmd/здоровья (вперёд/назад/стрейф/бег/мёртв и т.д.).
	void					UpdateConditions( void );
	// [EN] SetViewAngles: sets the player's viewAngles (and related command/delta state) to the given angles. / [RU] SetViewAngles: задаёт viewAngles игрока (и связанное состояние команды/дельты) указанными углами.
	void					SetViewAngles( const idAngles &angles );

							// [EN] Existing comment translation: "delta view angles to allow movers to rotate the view of the player" - UpdateDeltaViewAngles applies mover/vehicle rotation to view angles. / [RU] Перевод существующего комментария: «дельта углов вида, чтобы движущиеся платформы могли вращать вид игрока» — UpdateDeltaViewAngles применяет поворот от mover/техники к углам вида.
							// delta view angles to allow movers to rotate the view of the player
	// [EN] UpdateDeltaViewAngles: adds the given angles as delta to viewAngles/spawn/view state so movers or scripted objects can rotate the player's view smoothly. / [RU] UpdateDeltaViewAngles: добавляет заданные углы как дельту к viewAngles/состоянию вида, чтобы mover или скриптовые объекты плавно вращали вид игрока.
	void					UpdateDeltaViewAngles( const idAngles &angles );

	// [EN] Collide: virtual collision callback when the player physics hits something (step/landing/hazard/crush logic); returns whether handled. / [RU] Collide: виртуальный колбэк столкновения физики игрока (ступеньки/приземление/опасность/сдавливание); возвращает признак обработки.
	virtual bool			Collide( const trace_t &collision, const idVec3 &velocity );

	// [EN] GetAASLocation: virtual override computing the player's AAS navigation area/position for AI tracking (ignores aas argument? writes pos and areaNum). / [RU] GetAASLocation: виртуальное переопределение, вычисляющее AAS-область/позицию игрока для отслеживания ИИ (записывает pos и areaNum).
	virtual void			GetAASLocation( idAAS *aas, idVec3 &pos, int &areaNum ) const;
	// [EN] GetAIAimTargets: outputs world positions of the player's head and chest (derived from lastSightPos/joints) used by monsters to aim at the player. / [RU] GetAIAimTargets: выдаёт мировые позиции головы и груди игрока (по lastSightPos/костям) для прицеливания монстров.
	virtual void			GetAIAimTargets( const idVec3 &lastSightPos, idVec3 &headPos, idVec3 &chestPos );
	// [EN] DamageFeedback: virtual damage feedback/notification for the victim/inflictor (MP hit confirmation, armor/damage adjustments); shown to the player as hit markers/sounds. / [RU] DamageFeedback: виртуальная обратная связь по урону для жертвы/источника (MP подтверждение попадания, корректировки брони/урона); показывается игроку как маркеры/звуки попадания.
	virtual void			DamageFeedback( idEntity *victim, idEntity *inflictor, int &damage );
	// [EN] CalcDamagePoints: computes how much health damage and armor damage the player would take from damageDef at damageScale/location (no damage applied); used by AI/saving throw and actual Damage. / [RU] CalcDamagePoints: вычисляет, сколько урона здоровью и броне получит игрок от damageDef при damageScale/location (без применения); используется ИИ/спасбросом и реальным Damage.
	void					CalcDamagePoints(  idEntity *inflictor, idEntity *attacker, const idDict *damageDef,
							   const float damageScale, const int location, int *health, int *armor );
	// [EN] Damage: virtual override applying a damage definition to the player: armor absorption, health loss, pain/view kick, heartbeat, death/gibs triggers; affects every hit the player takes. / [RU] Damage: виртуальное переопределение применения damage-def к игроку: поглощение бронёй, потеря здоровья, боль/толчок вида, пульс, смерть/гиббсы; влияет на каждый полученный игроком удар.
	virtual	void			Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName, const float damageScale, const int location );

							// [EN] Existing comment translation: "use exitEntityNum to specify a teleport with private camera view and delayed exit" - Teleport's destination parameter selects that mode. / [RU] Перевод существующего комментария: «используйте exitEntityNum, чтобы задать телепорт с приватной камерой и отложенным выходом» — параметр destination у Teleport включает этот режим.
							// use exitEntityNum to specify a teleport with private camera view and delayed exit
	// [EN] Teleport: virtual override moving the player to origin/angles; if destination != NULL it starts a private-camera teleport with delayed exit, otherwise instant move with view/velocity reset. / [RU] Teleport: виртуальное переопределение переноса игрока в origin/углы; при destination != NULL запускает телепорт с приватной камерой и отложенным выходом, иначе мгновенный перенос со сбросом вида/скорости.
	virtual void			Teleport( const idVec3 &origin, const idAngles &angles, idEntity *destination );

	// [EN] Kill: kills the player immediately; delayRespawn controls respawn delay (MP), nodamage skips damage effects/gibs; triggers death flow. / [RU] Kill: немедленно убивает игрока; delayRespawn задаёт задержку респавна (MP), nodamage пропускает эффекты урона/гиббсы; запускает смерть.
	void					Kill( bool delayRespawn, bool nodamage );
	// [EN] Killed: virtual death handler: stops weapon/sounds, drops weapon, sets AI_DEAD/view/killer look, death skin, gibs, and respawn/save handling. / [RU] Killed: виртуальный обработчик смерти: останавливает оружие/звуки, бросает оружие, ставит AI_DEAD/взгляд на убийцу/кожу смерти/гиббсы и респавн/сохранение.
	virtual void			Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location );
	// [EN] StartFxOnBone: starts a named particle/effect system attached to a named bone/joint of the player model (scripted effects). / [RU] StartFxOnBone: запускает именованную систему частиц/эффектов на указанной кости/суставе модели игрока (сценарные эффекты).
	void					StartFxOnBone(const char *fx, const char *bone);

	// [EN] GetRenderView: returns pointer to the renderView_t built from the current player camera (origin/axis/FOV/viewport) for rendering. / [RU] GetRenderView: возвращает указатель на renderView_t текущей камеры игрока (origin/axis/FOV/вьюпорт) для рендера.
	renderView_t *			GetRenderView( void );
	// [EN] CalculateRenderView: updates renderView_t each player tic (camera interpolation, FOV, third-person/focus/private camera, damage kicks; original trailing comment translated). / [RU] CalculateRenderView: обновляет renderView_t каждый тик игрока (интерполяция камеры, FOV, третье лицо/фокус/приватная камера, толчки урона; перевод оригинального комментария).
	void					CalculateRenderView( void );	// called every tic by player code
	// [EN] CalculateFirstPersonView: computes firstPersonViewOrigin/Axis (always valid even in third-person) used as base for weapon/view/eye positions. / [RU] CalculateFirstPersonView: вычисляет firstPersonViewOrigin/Axis (валидны даже в третьем лице) как базу для оружия/вида/глаз.
	void					CalculateFirstPersonView( void );

	// [EN] DrawHUD: synchronizes HUD GUI state (health, armor, ammo, weapon, objectives, pickups, messages) before/idUserInterface draws it. / [RU] DrawHUD: синхронизирует состояние HUD GUI (здоровье, броня, патроны, оружие, цели, подборы, сообщения) перед отрисовкой idUserInterface.
	void					DrawHUD( idUserInterface *hud );

	// [EN] WeaponFireFeedback: called when the weapon fires: triggers view kick/twitch/blink and sets AI_WEAPON_FIRED from weaponDef. / [RU] WeaponFireFeedback: вызывается при выстреле: запускает отдачу/рывок/моргание вида и ставит AI_WEAPON_FIRED по weaponDef.
	void					WeaponFireFeedback( const idDict *weaponDef );

	// [EN] DefaultFov: returns the player's base field-of-view angle (from FOV cvar/config) before zoom/influence modifiers. / [RU] DefaultFov: возвращает базовый угол обзора игрока (из cvar/конфига FOV) до модификаторов зума/влияния.
	float					DefaultFov( void ) const;
	// [EN] CalcFov: computes current FOV including zoom, centerView/interpolation, influence and cinematic overrides; honorZoom allows ignoring zoom when false. / [RU] CalcFov: вычисляет текущий FOV с учётом зума, centerView/интерполяции, влияния и катсцен; honorZoom=false позволяет игнорировать зум.
	float					CalcFov( bool honorZoom );
	// [EN] CalculateViewWeaponPos: computes world origin/axis for the first-person weapon viewmodel (bob/sway/zoom offsets) for rendering. / [RU] CalculateViewWeaponPos: вычисляет мировые origin/axis модели оружия от первого лица (покачивание/инерция/зум) для отрисовки.
	void					CalculateViewWeaponPos( idVec3 &origin, idMat3 &axis );
	// [EN] GetEyePosition: returns the player's eye/camera world position (first-person view origin adjusted for crouch/view offset) for AI and traces. / [RU] GetEyePosition: возвращает мировую позицию глаз/камеры игрока (origin вида от первого лица с учётом приседа/смещения) для ИИ и трасс.
	idVec3					GetEyePosition( void ) const;
	// [EN] GetViewPos: outputs current camera origin and axis (including third-person/private/focus cameras and interpolation). / [RU] GetViewPos: выдаёт текущие origin и axis камеры (включая третье лицо/приватную/фокусную камеры и интерполяцию).
	void					GetViewPos( idVec3 &origin, idMat3 &axis ) const;
	// [EN] OffsetThirdPersonView: computes a third-person camera position behind/above the player at angle/range/height, optionally clipping against world geometry. / [RU] OffsetThirdPersonView: вычисляет позицию камеры от третьего лица позади/выше игрока на angle/range/height с опциональной обрезкой по геометрии мира.
	void					OffsetThirdPersonView( float angle, float range, float height, bool clip );

	// [EN] Give(statname,value): grants a player stat from scripts (health/stamina/heartRate/air/...); returns true if applied (false if dead or already full). / [RU] Give(statname,value): выдаёт стат игроку из скриптов (health/stamina/heartRate/air/...); true если применено (false если мёртв или уже максимум).
	bool					Give( const char *statname, const char *value );
	// [EN] GiveItem(idItem*): gives an idItem entity's inventory dict to the player and removes/frees the world item; updates HUD. / [RU] GiveItem(idItem*): передаёт словарь инвентаря сущности idItem игроку и убирает/освобождает предмет из мира; обновляет HUD.
	bool					GiveItem( idItem *item );
	// [EN] GiveItem(name): gives an item by entityDef/class name (creates/uses item def data) to the player's inventory. / [RU] GiveItem(name): выдаёт предмет по имени entityDef/класса (создаёт/использует данные def) в инвентарь игрока.
	void					GiveItem( const char *name );
	// [EN] GiveHealthPool: adds amt health to healthPool so it is gradually restored over time (health stations/pickups). / [RU] GiveHealthPool: добавляет amt здоровья в healthPool для постепенного восстановления со временем (станции/аптечки).
	void					GiveHealthPool( float amt );

	// [EN] GiveInventoryItem(idDict*): adds a generic inventory item dictionary (inv_* keys, e.g. PDAs/keys/videos/emails) to inventory.items and processes its effects. / [RU] GiveInventoryItem(idDict*): добавляет словарь общего предмета инвентаря (ключи inv_*, например PDA/ключи/видео/письма) в inventory.items и применяет его эффекты.
	bool					GiveInventoryItem( idDict *item );
	// [EN] RemoveInventoryItem(idDict*): removes an inventory item dictionary from inventory.items (and frees it). / [RU] RemoveInventoryItem(idDict*): удаляет словарь предмета инвентаря из inventory.items (и освобождает его).
	void					RemoveInventoryItem( idDict *item );
	// [EN] GiveInventoryItem(name): finds/creates an inventory item by name and gives it to the player; returns true on success. / [RU] GiveInventoryItem(name): находит/создаёт предмет инвентаря по имени и выдаёт его игроку; true при успехе.
	bool					GiveInventoryItem( const char *name );
	// [EN] RemoveInventoryItem(name): removes an inventory item by name if present. / [RU] RemoveInventoryItem(name): удаляет предмет инвентаря по имени, если он есть.
	void					RemoveInventoryItem( const char *name );
	// [EN] FindInventoryItem: returns pointer to an owned inventory item dictionary with the given name, or NULL. / [RU] FindInventoryItem: возвращает указатель на словарь принадлежащего предмета инвентаря с данным именем или NULL.
	idDict *				FindInventoryItem( const char *name );

	// [EN] GivePDA: adds PDA pdaName to inventory.pdas and processes its inv_* data (emails/videos/security/objectives) from item dict if provided. / [RU] GivePDA: добавляет PDA pdaName в inventory.pdas и обрабатывает его inv_* данные (письма/видео/безопасность/цели) из item при наличии.
	void					GivePDA( const char *pdaName, idDict *item );
	// [EN] GiveVideo: adds videoName to inventory.videos and shows/notifies the new video in HUD/PDA. / [RU] GiveVideo: добавляет videoName в inventory.videos и уведомляет о новом видео в HUD/PDA.
	void					GiveVideo( const char *videoName, idDict *item );
	// [EN] GiveEmail: adds emailName to inventory.emails (PDA email log) and notifies the player. / [RU] GiveEmail: добавляет emailName в inventory.emails (журнал писем PDA) и уведомляет игрока.
	void					GiveEmail( const char *emailName );
	// [EN] GiveSecurity: adds a security clearance/token name to inventory.pdaSecurity for locked doors/PDAs. / [RU] GiveSecurity: добавляет имя уровня/токена безопасности в inventory.pdaSecurity для запертых дверей/PDA.
	void					GiveSecurity( const char *security );
	// [EN] GiveObjective: adds a new objective (title/text/screenshot) to inventory.objectiveNames and shows HUD/PDA notification. / [RU] GiveObjective: добавляет новую цель (title/text/screenshot) в inventory.objectiveNames и показывает уведомление HUD/PDA.
	void					GiveObjective( const char *title, const char *text, const char *screenshot );
	// [EN] CompleteObjective: marks the objective with the given title as completed (removes/updates it in objective lists and HUD/PDA). / [RU] CompleteObjective: отмечает цель с данным title выполненной (убирает/обновляет её в списках целей и HUD/PDA).
	void					CompleteObjective( const char *title );

	// [EN] GivePowerUp: activates powerup index for time seconds; returns true if newly applied/refreshed. / [RU] GivePowerUp: активирует powerup на time секунд; возвращает true если применён/обновлён.
	bool					GivePowerUp( int powerup, int time );
	// [EN] ClearPowerUps: removes all active powerups from the player and restores base stats/skin. / [RU] ClearPowerUps: снимает все активные powerup'ы с игрока и восстанавливает базовые статы/кожу.
	void					ClearPowerUps( void );
	// [EN] PowerUpActive: returns true if the given powerup index is currently active (bit set and not expired). / [RU] PowerUpActive: возвращает true, если указанный powerup сейчас активен (бит установлен и не истёк).
	bool					PowerUpActive( int powerup ) const;
	// [EN] PowerUpModifier: returns the current multiplier for SPEED/PROJECTILE_DAMAGE/MELEE_DAMAGE/MELEE_DISTANCE from active powerups (1.0 if none). / [RU] PowerUpModifier: возвращает текущий множитель SPEED/PROJECTILE_DAMAGE/MELEE_DAMAGE/MELEE_DISTANCE от активных powerup'ов (1.0 если нет).
	float					PowerUpModifier( int type );

	// [EN] SlotForWeapon: scans def_weapon0..MAX_WEAPONS-1 to find the slot matching weaponName; returns index or -1. / [RU] SlotForWeapon: просматривает def_weapon0..MAX_WEAPONS-1 в поисках слота с weaponName; возвращает индекс или -1.
	int						SlotForWeapon( const char *weaponName );
	// [EN] Reload: starts reloading the current weapon if ammo/reload allowed; updates AI_RELOAD/HUD animation. / [RU] Reload: запускает перезарядку текущего оружия, если есть патроны/позволено; обновляет AI_RELOAD/анимацию HUD.
	void					Reload( void );
	// [EN] NextWeapon: selects the next weapon slot owned by the player. / [RU] NextWeapon: выбирает следующий принадлежащий игроку слот оружия.
	void					NextWeapon( void );
	// [EN] NextBestWeapon: picks the best owned weapon (e.g. highest priority with ammo) and switches to it. / [RU] NextBestWeapon: выбирает лучшее принадлежащее оружие (по приоритету и наличию патронов) и переключается на него.
	void					NextBestWeapon( void );
	// [EN] PrevWeapon: selects the previous owned weapon slot. / [RU] PrevWeapon: выбирает предыдущий принадлежащий слот оружия.
	void					PrevWeapon( void );
	// [EN] SelectWeapon: switches to weapon slot num (with lowering/raising animation); if force is true bypasses switch timers/restrictions. / [RU] SelectWeapon: переключается на слот оружия num (с анимацией опускания/подъёма); при force=true обходит таймеры/ограничения.
	void					SelectWeapon( int num, bool force );
	// [EN] DropWeapon: drops a weapon pickup entity at the player's position and removes it from inventory (died selects death-drop behavior). / [RU] DropWeapon: выбрасывает сущность оружия в позиции игрока и удаляет его из инвентаря (died задаёт вариант при смерти).
	void					DropWeapon( bool died ) ;
	// [EN] StealWeapon: steals/transfers the current weapon from another player (MP thief/steal mechanic) to this player. / [RU] StealWeapon: забирает/передаёт текущее оружие другого игрока этому игроку (MP-механика кражи).
	void					StealWeapon( idPlayer *player );
	// [EN] AddProjectilesFired: increments the player's fired-projectile statistics count by count. / [RU] AddProjectilesFired: увеличивает счётчик выпущенных снарядов игрока на count.
	void					AddProjectilesFired( int count );
	// [EN] AddProjectileHits: increments the player's projectile-hit statistics count by count. / [RU] AddProjectileHits: увеличивает счётчик попаданий снарядов игрока на count.
	void					AddProjectileHits( int count );
	// [EN] SetLastHitTime: records a hit at gameLocal.time (updates lastHitTime/lastHitToggle and plays hit confirmation feedback). / [RU] SetLastHitTime: фиксирует попадание на gameLocal.time (обновляет lastHitTime/lastHitToggle и проигрывает подтверждение попадания).
	void					SetLastHitTime( int time );
	// [EN] LowerWeapon: starts lowering the weapon viewmodel (before switching/PDA/interaction) via callbacks. / [RU] LowerWeapon: запускает опускание модели оружия (перед сменой/PDA/взаимодействием) через колбэки.
	void					LowerWeapon( void );
	// [EN] RaiseWeapon: starts raising the weapon viewmodel after lowering/switch. / [RU] RaiseWeapon: запускает подъём модели оружия после опускания/смены.
	void					RaiseWeapon( void );
	// [EN] WeaponLoweringCallback: called when lower animation completes (hides/switches weapon or opens PDA). / [RU] WeaponLoweringCallback: вызывается по завершении опускания (скрыть/сменить оружие или открыть PDA).
	void					WeaponLoweringCallback( void );
	// [EN] WeaponRisingCallback: called when raise animation completes (weapon becomes usable/visible). / [RU] WeaponRisingCallback: вызывается по завершении подъёма (оружие становится доступным/видимым).
	void					WeaponRisingCallback( void );
	// [EN] RemoveWeapon: removes the named weapon slot from inventory (and clears current/ideal weapon if it was selected). / [RU] RemoveWeapon: удаляет указанный слот оружия из инвентаря (и сбрасывает текущее/идеальное оружие, если оно было выбрано).
	void					RemoveWeapon( const char *weap );
	// [EN] CanShowWeaponViewmodel: returns whether the first-person weapon model should be drawn (not hidden, no influence/vehicle/cinematic block, weapon present). / [RU] CanShowWeaponViewmodel: возвращает, нужно ли рисовать модель оружия (не скрыто, нет блокировки influence/техникой/катсценой, оружие есть).
	bool					CanShowWeaponViewmodel( void ) const;

	// [EN] AddAIKill: increments the player's AI-kill statistic (used for Soul Cube charge/scoreboard/end stats). / [RU] AddAIKill: увеличивает счётчик убийств ИИ (заряд Soul Cube/табло/итоговая статистика).
	void					AddAIKill( void );
	// [EN] SetSoulCubeProjectile: stores the current Soul Cube projectile pointer (NULL when home) for tracking/return logic. / [RU] SetSoulCubeProjectile: сохраняет указатель текущего снаряда Soul Cube (NULL когда дома) для отслеживания/возврата.
	void					SetSoulCubeProjectile( idProjectile *projectile );

	// [EN] AdjustHeartRate: interpolates heartRate to target over timeInSecs after delay; force=true restarts the interpolation immediately. / [RU] AdjustHeartRate: интерполирует heartRate к target за timeInSecs после задержки; force=true сразу перезапускает интерполяцию.
	void					AdjustHeartRate( int target, float timeInSecs, float delay, bool force );
	// [EN] SetCurrentHeartRate: computes the target heart rate from health/stamina/damage/death and starts/adjusts heartInfo interpolation and heartbeat sound timing. / [RU] SetCurrentHeartRate: вычисляет целевой пульс по здоровью/выносливости/урону/смерти и запускает/корректирует интерполяцию heartInfo и тайминг сердцебиения.
	void					SetCurrentHeartRate( void );
	// [EN] GetBaseHeartRate: returns the base heart rate from health/stamina state (before damage/death additions) used by SetCurrentHeartRate. / [RU] GetBaseHeartRate: возвращает базовый пульс по здоровью/выносливости (до добавок урона/смерти) для SetCurrentHeartRate.
	int						GetBaseHeartRate( void );
	// [EN] UpdateAir: handles breathing/oxygen: when in a vacuum/airless volume drains airTics, damages the player when empty, and refills otherwise; updates heartbeat/gasp sounds. / [RU] UpdateAir: обрабатывает дыхание/кислород: в вакууме/без воздуха тратит airTics, наносит урон при нуле и восполняет иначе; обновляет звуки/сердцебиение.
	void					UpdateAir( void );

	// [EN] HandleSingleGuiCommand: executes one HUD/PDA GUI command line from entityGui (open PDA, play video/audio, security, switch tabs); returns true if recognized. / [RU] HandleSingleGuiCommand: выполняет одну команду HUD/PDA GUI от entityGui (открыть PDA, включить видео/аудио, безопасность, вкладки); возвращает true если распознана.
	virtual bool			HandleSingleGuiCommand( idEntity *entityGui, idLexer *src );
	// [EN] GuiActive: inline helper returning true when the player has a focused GUI entity (focusGUIent != NULL), so attack/use clicks target the GUI. / [RU] GuiActive: inline-помощник, возвращающий true если у игрока есть GUI-сущность в фокусе (focusGUIent != NULL), чтобы атака/использование кликали по GUI.
	bool					GuiActive( void ) { return focusGUIent != NULL; }

	// [EN] PerformImpulse: executes a player impulse number (IMPULSE_*): weapon selection, PDA/scoreboard toggles, spectator/cheats/script impulses, etc. / [RU] PerformImpulse: выполняет импульс игрока (IMPULSE_*): выбор оружия, переключение PDA/табло, наблюдатель/читы/скриптовые импульсы и т.п.
	void					PerformImpulse( int impulse );
	// [EN] Spectate: requests/toggles spectator mode for this player (server/clients sync), with optional spectate flag. / [RU] Spectate: запрашивает/переключает режим наблюдателя для игрока (синхронизация сервер/клиенты), с флагом spectate.
	void					Spectate( bool spectate );
	// [EN] TogglePDA: opens/closes the PDA GUI (objectiveSystem / weapon_pda) and updates pdaOpened/HUD/view. / [RU] TogglePDA: открывает/закрывает GUI PDA (objectiveSystem / weapon_pda) и обновляет pdaOpened/HUD/вид.
	void					TogglePDA( void );
	// [EN] ToggleScoreboard: toggles the multiplayer scoreboard display flag. / [RU] ToggleScoreboard: переключает показ многопользовательского табло.
	void					ToggleScoreboard( void );
	// [EN] RouteGuiMouse: forwards mouse cursor/movement coordinates from the player to the currently focused GUI (hud/PDA/vehicle) so GUI buttons respond. / [RU] RouteGuiMouse: передаёт координаты/движение курсора мыши игрока в текущий фокусный GUI (hud/PDA/техника), чтобы кнопки отвечали.
	void					RouteGuiMouse( idUserInterface *gui );
	// [EN] UpdateHud: refreshes the HUD interface (stats, weapon, ammo, objectives, pickups, messages) before drawing. / [RU] UpdateHud: обновляет интерфейс HUD (статы, оружие, патроны, цели, подборы, сообщения) перед отрисовкой.
	void					UpdateHud( void );
	// [EN] GetPDA: returns the currently selected PDA declaration (from inventory.pdas[selPDA]) or NULL. / [RU] GetPDA: возвращает декларацию выбранного PDA (из inventory.pdas[selPDA]) или NULL.
	const idDeclPDA *		GetPDA( void ) const;
	// [EN] GetVideo: returns the idDeclVideo at inventory.videos[index] (for PDA video playback) or NULL. / [RU] GetVideo: возвращает idDeclVideo из inventory.videos[index] (для проигрывания видео PDA) или NULL.
	const idDeclVideo *		GetVideo( int index );
	// [EN] SetInfluenceFov: sets an FOV override used by influence/cinematic effects (0 = normal). / [RU] SetInfluenceFov: задаёт переопределение FOV для эффектов влияния/катсцен (0 = обычный).
	void					SetInfluenceFov( float fov );
	// [EN] SetInfluenceView: applies a scripted visual influence overlay/entity: material/skin/radius on ent (e.g. Hell/time-warp hallucination effects). / [RU] SetInfluenceView: применяет сценарный визуальный оверлей/сущность: материал/кожу/радиус на ent (например эффекты ада/искажения времени).
	void					SetInfluenceView( const char *mtr, const char *skinname, float radius, idEntity *ent );
	// [EN] SetInfluenceLevel: sets influenceActive level (0 none, 1 no gun/HUD, 2 no movement, 3 slow movement) and updates HUD/controls. / [RU] SetInfluenceLevel: задаёт уровень influenceActive (0 нет, 1 без оружия/HUD, 2 без движения, 3 замедление) и обновляет HUD/управление.
	void					SetInfluenceLevel( int level );
	// [EN] GetInfluenceLevel: returns current influenceActive level. / [RU] GetInfluenceLevel: возвращает текущий уровень influenceActive.
	int						GetInfluenceLevel( void ) { return influenceActive; };
	// [EN] SetPrivateCameraView: attaches/detaches a private idCamera view (teleporters, cinematics, scripted camera) overriding the player's own view. / [RU] SetPrivateCameraView: прикрепляет/отключает приватную камеру idCamera (телепорты, катсцены, сценарная камера), заменяя собственный вид игрока.
	void					SetPrivateCameraView( idCamera *camView );
	// [EN] GetPrivateCameraView: returns the current private camera view pointer or NULL. / [RU] GetPrivateCameraView: возвращает указатель текущей приватной камеры или NULL.
	idCamera *				GetPrivateCameraView( void ) const { return privateCameraView; }
	// [EN] StartFxFov: starts an FOV effect (zoom in/out transition) for duration seconds, using zoomFov interpolation; posts Stop event when finished. / [RU] StartFxFov: запускает эффект FOV (переход зума) на duration секунд через интерполяцию zoomFov; по завершении шлёт событие остановки.
	void					StartFxFov( float duration  );
	// [EN] UpdateHudWeapon: sends weapon HUD data (weapon name/slot/icon/ammo/clip/ready) to the HUD; flashWeapon optionally triggers pickup/flash animation. / [RU] UpdateHudWeapon: передаёт в HUD данные оружия (имя/слот/иконку/патроны/магазин/готовность); flashWeapon при необходимости запускает анимацию.
	void					UpdateHudWeapon( bool flashWeapon = true );
	// [EN] UpdateHudStats: sends health/armor/stamina/heart-rate/air statistics to the given HUD interface. / [RU] UpdateHudStats: передаёт в указанный HUD статистику здоровья/брони/выносливости/пульса/воздуха.
	void					UpdateHudStats( idUserInterface *hud );
	// [EN] UpdateHudAmmo: sends current ammo counts, clip counts and ammo icons/names to the given HUD interface. / [RU] UpdateHudAmmo: передаёт в указанный HUD текущие количества патронов, магазины и иконки/имена патронов.
	void					UpdateHudAmmo( idUserInterface *hud );
	// [EN] Event_StopAudioLog: event handler that stops the currently playing PDA audio log (pdaAudio/pdaVideoWave) and restores normal state. / [RU] Event_StopAudioLog: обработчик события, останавливающий текущий аудио-лог PDA (pdaAudio/pdaVideoWave) и возвращающий обычное состояние.
	void					Event_StopAudioLog( void );
	// [EN] StartAudioLog: starts playing the currently selected PDA audio/video log (sound/video wave) and schedules its stop. / [RU] StartAudioLog: запускает проигрывание выбранного аудио/видео-лога PDA и планирует его остановку.
	void					StartAudioLog( void );
	// [EN] StopAudioLog: stops any playing PDA audio log/video wave and resets associated playback state. / [RU] StopAudioLog: останавливает проигрываемый аудио-лог/видео-волну PDA и сбрасывает состояние воспроизведения.
	void					StopAudioLog( void );
	// [EN] ShowTip: displays a HUD tip with title/tip text; autoHide hides it after its configured time. / [RU] ShowTip: показывает подсказку HUD с заголовком/текстом; autoHide скрывает её по истечении времени.
	void					ShowTip( const char *title, const char *tip, bool autoHide );
	// [EN] HideTip: hides the current HUD tip immediately (tipUp = false). / [RU] HideTip: немедленно скрывает текущую подсказку HUD (tipUp = false).
	void					HideTip( void );
	// [EN] IsTipVisible: returns tipUp (true while a tip is displayed). / [RU] IsTipVisible: возвращает tipUp (true пока подсказка показана).
	bool					IsTipVisible( void ) { return tipUp; };
	// [EN] ShowObjective: displays an objective popup for the named objective (finds it in objectiveNames and shows text/screenshot; objectiveUp=true). / [RU] ShowObjective: показывает всплывающую цель с указанным именем (ищет в objectiveNames, показывает текст/скриншот; objectiveUp=true).
	void					ShowObjective( const char *obj );
	// [EN] HideObjective: hides the objective popup (objectiveUp = false). / [RU] HideObjective: скрывает всплывающую цель (objectiveUp = false).
	void					HideObjective( void );

	// [EN] ClientPredictionThink: virtual client-side prediction tick in multiplayer: replays usercmd/movement/weapon prediction to hide latency. / [RU] ClientPredictionThink: виртуальный тик клиентского предсказания в мультиплеере: повторяет usercmd/движение/оружие, скрывая задержку сети.
	virtual void			ClientPredictionThink( void );
	// [EN] WriteToSnapshot: serializes the player entity state (physics, view, flags, state) into a multiplayer snapshot delta. / [RU] WriteToSnapshot: сериализует состояние сущности игрока (физика, вид, флаги) в дельту мультиплеерного снимка.
	virtual void			WriteToSnapshot( idBitMsgDelta &msg ) const;
	// [EN] ReadFromSnapshot: reads the player entity state written by WriteToSnapshot from a multiplayer snapshot. / [RU] ReadFromSnapshot: читает состояние сущности игрока, записанное WriteToSnapshot, из мультиплеерного снимка.
	virtual void			ReadFromSnapshot( const idBitMsgDelta &msg );
	// [EN] WritePlayerStateToSnapshot: serializes player-specific gameplay state (health, armor, ammo, weapons, powerups, weapon slot, etc.) into a snapshot delta. / [RU] WritePlayerStateToSnapshot: сериализует игровое состояние игрока (здоровье, броню, патроны, оружие, powerup'ы, слот оружия и т.п.) в дельту снимка.
	void					WritePlayerStateToSnapshot( idBitMsgDelta &msg ) const;
	// [EN] ReadPlayerStateFromSnapshot: reads the player gameplay state written by WritePlayerStateToSnapshot (updating HUD/inventory on clients). / [RU] ReadPlayerStateFromSnapshot: читает игровое состояние игрока, записанное WritePlayerStateToSnapshot (обновляя HUD/инвентарь на клиентах).
	void					ReadPlayerStateFromSnapshot( const idBitMsgDelta &msg );

	// [EN] ServerReceiveEvent: handles a custom player event on the server (powerup/spectate/teleport/impulse etc.) from a client message; returns true if handled. / [RU] ServerReceiveEvent: обрабатывает пользовательское событие игрока на сервере (powerup/наблюдатель/телепорт/импульс и т.п.) из сообщения клиента; true если обработано.
	virtual bool			ServerReceiveEvent( int event, int time, const idBitMsg &msg );

	// [EN] GetPhysicsToVisualTransform: computes visual interpolation offset/axis from the player's physics for smooth rendering in MP; returns true if a visual transform is used. / [RU] GetPhysicsToVisualTransform: вычисляет смещение/ось визуальной интерполяции от физики игрока для плавного рендера в MP; возвращает true если визуальный трансформ используется.
	virtual bool			GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis );
	// [EN] GetPhysicsToSoundTransform: computes the sound listener origin/axis from the player's physics/view so audio is positioned from the player's ears; returns true. / [RU] GetPhysicsToSoundTransform: вычисляет origin/axis слушателя звука из физики/вида игрока, чтобы звук позиционировался от его ушей; возвращает true.
	virtual bool			GetPhysicsToSoundTransform( idVec3 &origin, idMat3 &axis );

	// [EN] ClientReceiveEvent: handles a custom player event on a client (powerup/spectate/teleport/impulse/exit-teleporter etc.); returns true if handled. / [RU] ClientReceiveEvent: обрабатывает пользовательское событие игрока на клиенте (powerup/наблюдатель/телепорт/импульс/выход из телепорта и т.п.); true если обработано.
	virtual bool			ClientReceiveEvent( int event, int time, const idBitMsg &msg );
	// [EN] IsReady: inline returns ready || forcedReady (player ready-up state in MP). / [RU] IsReady: inline возвращает ready || forcedReady (готовность игрока в MP).
	bool					IsReady( void );
	// [EN] IsRespawning: inline returns respawning flag (true while in SpawnToPoint for telefrag checks). / [RU] IsRespawning: inline возвращает флаг respawning (true во время SpawnToPoint для проверки телефрага).
	bool					IsRespawning( void );
	// [EN] IsInTeleport: inline returns true while teleportEntity is set (teleport sequence in progress). / [RU] IsInTeleport: inline возвращает true пока задан teleportEntity (идёт телепорт).
	bool					IsInTeleport( void );

	// [EN] GetInfluenceEntity: inline returns influenceEntity (entity targeted by the current influence effect, e.g. hell/visor). / [RU] GetInfluenceEntity: inline возвращает influenceEntity (сущность эффекта влияния, например ад/визор).
	idEntity				*GetInfluenceEntity( void ) { return influenceEntity; };
	// [EN] GetInfluenceMaterial: inline returns influenceMaterial used for the influence overlay/visor. / [RU] GetInfluenceMaterial: inline возвращает influenceMaterial для оверлея/визора влияния.
	const idMaterial		*GetInfluenceMaterial( void ) { return influenceMaterial; };
	// [EN] GetInfluenceRadius: inline returns influenceRadius of the current influence effect. / [RU] GetInfluenceRadius: inline возвращает influenceRadius текущего эффекта влияния.
	float					GetInfluenceRadius( void ) { return influenceRadius; };

	// [EN] Existing comment translation: "server side work for in/out of spectate. takes care of spawning it into the world as well" - describes ServerSpectate. / [RU] Перевод существующего комментария: «серверная работа для входа/выхода из наблюдения, включая спавн в мире» — описывает ServerSpectate.
	// server side work for in/out of spectate. takes care of spawning it into the world as well
	// [EN] ServerSpectate: server-side switch into/out of spectator: spawns/despawns player body, changes clip model/physics, sends spectate state and initializes view origin. / [RU] ServerSpectate: серверное переключение в/из наблюдателя: спавнит/убирает тело игрока, меняет клип-модель/физику, рассылает состояние и задаёт origin вида.
	void					ServerSpectate( bool spectate );
	// [EN] Existing comment translation: "for very specific usage. != GetPhysics()" - GetPlayerPhysics returns the concrete idPhysics_Player rather than the base physics pointer. / [RU] Перевод существующего комментария: «для очень специфичного использования. != GetPhysics()» — GetPlayerPhysics возвращает конкретную idPhysics_Player, а не базовый указатель физики.
	// for very specific usage. != GetPhysics()
	// [EN] GetPlayerPhysics: returns &physicsObj (the idPhysics_Player instance) for player-specific physics access. / [RU] GetPlayerPhysics: возвращает &physicsObj (экземпляр idPhysics_Player) для доступа к физике игрока.
	idPhysics				*GetPlayerPhysics( void );
	// [EN] TeleportDeath: handles a kill at a teleporter exit identified by killer entity number (obituary/telefrag/death effects). / [RU] TeleportDeath: обрабатывает смерть на выходе из телепорта от сущности killer (obituary/телефраг/эффекты смерти).
	void					TeleportDeath( int killer );
	// [EN] SetLeader: sets the leader flag used in sudden-death/last-man game logic. / [RU] SetLeader: задаёт флаг лидера для логики sudden-death/last-man.
	void					SetLeader( bool lead );
	// [EN] IsLeader: returns leader flag. / [RU] IsLeader: возвращает флаг лидера.
	bool					IsLeader( void );

	// [EN] UpdateSkinSetup: selects baseSkinName/skin from userInfo team ("Blue" TDM -> blue marine, else red) or ui_skin, sets colorBarIndex, triggers team switch if latchedTeam changed, update optional powerUpSkin; called on spawn/userInfo changes. / [RU] UpdateSkinSetup: выбирает baseSkinName/skin из команды userInfo (TDM "Blue" -> синий морпех, иначе красный) или ui_skin, задаёт colorBarIndex, переключает команду при смене latchedTeam, обновляет powerUpSkin; вызывается при спавне/смене userInfo.
	void					UpdateSkinSetup( bool restart );

	// [EN] OnLadder: returns true if the player physics is currently on a ladder (blocks AI path/affects movement). / [RU] OnLadder: возвращает true если физика игрока сейчас на лестнице (влияет на путь ИИ/движение).
	bool					OnLadder( void ) const;

	// [EN] UpdatePlayerIcons: recomputes the MP player icon (team/ready/health/spectate status) from current player state. / [RU] UpdatePlayerIcons: пересчитывает MP-иконку игрока (команда/готовность/здоровье/наблюдение) по текущему состоянию.
	virtual	void			UpdatePlayerIcons( void );
	// [EN] DrawPlayerIcons: renders the MP player name/status icon above the player in the 3D view (virtual override). / [RU] DrawPlayerIcons: рисует MP-иконку имени/статуса игрока над ним в 3D-виде (виртуальное переопределение).
	virtual	void			DrawPlayerIcons( void );
	// [EN] HidePlayerIcons: hides the MP player icons (virtual override). / [RU] HidePlayerIcons: скрывает MP-иконки игроков (виртуальное переопределение).
	virtual	void			HidePlayerIcons( void );
	// [EN] NeedsIcon: returns whether this player currently needs an MP icon (e.g. not spectator/valid local context). / [RU] NeedsIcon: возвращает, нужна ли этому игроку MP-иконка сейчас (например не наблюдатель/подходящий контекст).
	bool					NeedsIcon( void );

	// [EN] SelfSmooth: returns whether camera/visual self-smoothing interpolation is enabled for this player (MP). / [RU] SelfSmooth: возвращает, включена ли интерполяция сглаживания вида для игрока (MP).
	bool					SelfSmooth( void );
	// [EN] SetSelfSmooth: enables/disables self-smoothing flag (MP prediction/visual smoothing). / [RU] SetSelfSmooth: включает/отключает флаг сглаживания (MP-предсказание/визуал).
	void					SetSelfSmooth( bool b );

private:
	// [EN] hipJoint: joint handle of the player model's hip (used for leg/body calculations). / [RU] hipJoint: хэндл кости бедра модели игрока (расчёты ног/тела).
	jointHandle_t			hipJoint;
	// [EN] chestJoint: joint handle of the chest (aim targets, FX attachment). / [RU] chestJoint: хэндл кости груди (цели прицеливания, привязка эффектов).
	jointHandle_t			chestJoint;
	// [EN] headJoint: joint handle of the head (aim targets, head FX). / [RU] headJoint: хэндл кости головы (цели прицеливания, эффекты головы).
	jointHandle_t			headJoint;

	// [EN] physicsObj: the player's idPhysics_Player physics controller (walk/run/crouch/jump/ladder/water/noclip movement) (original trailing comment: "player physics"). / [RU] physicsObj: физический контроллер игрока idPhysics_Player (ходьба/бег/присед/прыжок/лестница/вода/noclip) (оригинальный комментарий: "player physics").
	idPhysics_Player		physicsObj;			// player physics

	// [EN] aasLocation: cached AAS area/world position of the player used by AI tracking (original trailing comment translated). / [RU] aasLocation: кэшированная AAS-область/мировая позиция игрока для отслеживания ИИ (перевод оригинального комментария).
	idList<aasLocation_t>	aasLocation;		// for AI tracking the player

	// [EN] bobFoot: which foot is currently stepping (0/1) for footstep/bob alternation. / [RU] bobFoot: какая нога сейчас шагает (0/1) для чередования шагов/покачивания.
	int						bobFoot;
	// [EN] bobFrac: fractional progress through the current view-bob cycle. / [RU] bobFrac: дробный прогресс текущего цикла покачивания вида.
	float					bobFrac;
	// [EN] bobfracsin: cached sine of the bob phase for view/weapon bob offsets. / [RU] bobfracsin: кэшированный синус фазы покачивания для смещений вида/оружия.
	float					bobfracsin;
	// [EN] bobCycle: view-bob/footstep cycle counter (original trailing comment translated: "for view bobbing and footstep generation"). / [RU] bobCycle: счётчик цикла покачивания/шагов (перевод оригинального комментария: "for view bobbing and footstep generation").
	int						bobCycle;			// for view bobbing and footstep generation
	// [EN] xyspeed: horizontal speed magnitude used for bob/leg animation and step detection. / [RU] xyspeed: величина горизонтальной скорости для покачивания/анимации ног/шагов.
	float					xyspeed;
	// [EN] stepUpTime: gameLocal.time (ms) when the player last stepped up (smooth view/stair handling). / [RU] stepUpTime: gameLocal.time (мс) последнего шага вверх (сглаживание вида/лестниц).
	int						stepUpTime;
	// [EN] stepUpDelta: vertical amount of the last step-up, smoothed into the camera. / [RU] stepUpDelta: вертикальная величина последнего шага вверх для сглаживания камеры.
	float					stepUpDelta;
	// [EN] idealLegsYaw: desired leg/body yaw derived from movement direction. / [RU] idealLegsYaw: желаемый yaw ног/тела по направлению движения.
	float					idealLegsYaw;
	// [EN] legsYaw: current smoothed leg/body yaw. / [RU] legsYaw: текущий сглаженный yaw ног/тела.
	float					legsYaw;
	// [EN] legsForward: true while legs are facing/moving forward (for leg animation/step logic). / [RU] legsForward: true пока ноги направлены/движутся вперёд (логика анимации ног/шагов).
	bool					legsForward;
	// [EN] oldViewYaw: previous frame's view yaw for turn/bob interpolation. / [RU] oldViewYaw: yaw вида прошлого кадра для интерполяции поворота/покачивания.
	float					oldViewYaw;
	// [EN] viewBobAngles: angular bob offsets added to the camera/weapon. / [RU] viewBobAngles: угловые смещения покачивания, добавляемые к камере/оружию.
	idAngles				viewBobAngles;
	// [EN] viewBob: positional bob offset added to the camera/weapon. / [RU] viewBob: позиционное смещение покачивания, добавляемое к камере/оружию.
	idVec3					viewBob;
	// [EN] landChange: landing view-deflection amount/state (camera dip on landing). / [RU] landChange: величина/состояние отклонения вида при приземлении (кивок камеры).
	int						landChange;
	// [EN] landTime: gameLocal.time (ms) when the last landing occurred. / [RU] landTime: gameLocal.time (мс) последнего приземления.
	int						landTime;

	// [EN] currentWeapon: slot index of the weapon currently in hand (-1 = none). / [RU] currentWeapon: индекс слота оружия в руках (-1 = нет).
	int						currentWeapon;
	// [EN] idealWeapon: slot index the player wants/switched to (transition target; current follows after lowering). / [RU] idealWeapon: индекс слота, на который игрок переключается (цель; current догоняет после опускания).
	int						idealWeapon;
	// [EN] previousWeapon: slot index of the weapon used before the current one (quick-switch/last weapon). / [RU] previousWeapon: индекс оружия, бывшего до текущего (быстрое переключение).
	int						previousWeapon;
	// [EN] weaponSwitchTime: gameLocal.time (ms) when the current weapon switch/lower-raise started. / [RU] weaponSwitchTime: gameLocal.time (мс) начала текущего переключения/опускания-подъёма оружия.
	int						weaponSwitchTime;
	// [EN] weaponEnabled: if false, the player cannot select/fire weapons (cuts/cinematics/influence). / [RU] weaponEnabled: если false, игрок не может выбирать/стрелять (катсцены/влияние).
	bool					weaponEnabled;
	// [EN] showWeaponViewModel: userInfo preference ui_showGun - draw first-person weapon model. / [RU] showWeaponViewModel: настройка userInfo ui_showGun — рисовать модель оружия от первого лица.
	bool					showWeaponViewModel;

	// [EN] skin: current skin declaration applied to the player model (from baseSkinName). / [RU] skin: текущая декларация кожи модели игрока (из baseSkinName).
	const idDeclSkin *		skin;
	// [EN] powerUpSkin: optional skin override from active powerups (e.g. invisibility/berserk look). / [RU] powerUpSkin: необязательная замена кожи от активных powerup'ов (вид невидимости/берсерка).
	const idDeclSkin *		powerUpSkin;
	// [EN] baseSkinName: base skin material name selected from userInfo/team before powerup overrides. / [RU] baseSkinName: базовое имя кожи из userInfo/команды до overrides powerup'ов.
	idStr					baseSkinName;

	// [EN] numProjectilesFired: statistic counter of projectiles fired by the player (original trailing comment: "number of projectiles fired"). / [RU] numProjectilesFired: счётчик выпущенных игроком снарядов (оригинальный комментарий: "number of projectiles fired").
	int						numProjectilesFired;	// number of projectiles fired
	// [EN] numProjectileHits: statistic counter of projectile hits on enemies/mobs (original trailing comment: "number of hits on mobs"). / [RU] numProjectileHits: счётчик попаданий снарядов по врагам (оригинальный комментарий: "number of hits on mobs").
	int						numProjectileHits;		// number of hits on mobs

	// [EN] airless: true while the player is in a vacuum/no-air area (air supply drains). / [RU] airless: true пока игрок в вакууме/без воздуха (запас воздуха тратится).
	bool					airless;
	// [EN] airTics: remaining air in physics tics (starts at pm_airTics, drops in vacuum; original trailing comment translated). / [RU] airTics: оставшийся воздух в тиках физики (стартует с pm_airTics, падает в вакууме; перевод оригинального комментария).
	int						airTics;				// set to pm_airTics at start, drops in vacuum
	// [EN] lastAirDamage: gameLocal.time (ms) when air depletion last damaged the player. / [RU] lastAirDamage: gameLocal.time (мс) последнего урона от нехватки воздуха.
	int						lastAirDamage;

	// [EN] gibDeath: true when the player died by gibbing (massive damage) rather than normal death. / [RU] gibDeath: true когда игрок погиб через гиббсы (огромный урон), а не обычную смерть.
	bool					gibDeath;
	// [EN] gibsLaunched: true once gib pieces have been spawned/launched for the current death. / [RU] gibsLaunched: true когда куски гиббсов уже созданы/запущены для текущей смерти.
	bool					gibsLaunched;
	// [EN] gibsDir: direction/impulse direction used to launch gib pieces. / [RU] gibsDir: направление импульса для разлёта кусков гиббсов.
	idVec3					gibsDir;

	// [EN] zoomFov: interpolator for zoom/FOV effect transitions (0..zoom target). / [RU] zoomFov: интерполятор переходов зума/FOV.
	idInterpolate<float>	zoomFov;
	// [EN] centerView: interpolator that temporarily centers/overrides the view (cutscene/damage/focus). / [RU] centerView: интерполятор временного центрирования/переопределения вида (катсцена/урон/фокус).
	idInterpolate<float>	centerView;
	// [EN] fxFov: true while a scripted FOV effect (StartFxFov) is active. / [RU] fxFov: true пока активен сценарный эффект FOV (StartFxFov).
	bool					fxFov;

	// [EN] influenceFov: FOV override value set by SetInfluenceFov (0 = none). / [RU] influenceFov: значение переопределения FOV из SetInfluenceFov (0 = нет).
	float					influenceFov;
	// [EN] influenceActive: current influence level 0..3 (original trailing comment translated: "1 == no gun or hud .. 2 == 1 + no movement"). / [RU] influenceActive: текущий уровень влияния 0..3 (перевод оригинального комментария: "1 == no gun or hud .. 2 == 1 + no movement").
	int						influenceActive;		// level of influence.. 1 == no gun or hud .. 2 == 1 + no movement
	// [EN] influenceEntity: entity associated with the current influence effect (e.g. vehicle/character source). / [RU] influenceEntity: сущность, связанная с текущим эффектом влияния.
	idEntity *				influenceEntity;
	// [EN] influenceMaterial: material used for the current influence overlay. / [RU] influenceMaterial: материал оверлея текущего влияния.
	const idMaterial *		influenceMaterial;
	// [EN] influenceRadius: radius used by the influence effect. / [RU] influenceRadius: радиус эффекта влияния.
	float					influenceRadius;
	// [EN] influenceSkin: skin override used by the current influence effect. / [RU] influenceSkin: замена кожи для текущего эффекта влияния.
	const idDeclSkin *		influenceSkin;

	// [EN] privateCameraView: active private idCamera overriding the player camera (teleporter/cinematic) or NULL. / [RU] privateCameraView: активная приватная idCamera, заменяющая камеру игрока (телепорт/катсцена), или NULL.
	idCamera *				privateCameraView;

	// [EN] NUM_LOGGED_VIEW_ANGLES: 64 - size of the ring buffer of recent view angles used for weapon turning offsets (original trailing comment translated). / [RU] NUM_LOGGED_VIEW_ANGLES: 64 — размер кольцевого буфера недавних углов вида для смещения поворота оружия (перевод оригинального комментария).
	static const int		NUM_LOGGED_VIEW_ANGLES = 64;		// for weapon turning angle offsets
	// [EN] loggedViewAngles: ring buffer of recent view angles indexed by gameLocal.framenum & (NUM_LOGGED_VIEW_ANGLES-1) (original trailing comment translated). / [RU] loggedViewAngles: кольцевой буфер последних углов вида с индексом gameLocal.framenum & (NUM_LOGGED_VIEW_ANGLES-1) (перевод оригинального комментария).
	idAngles				loggedViewAngles[NUM_LOGGED_VIEW_ANGLES];	// [gameLocal.framenum&(LOGGED_VIEW_ANGLES-1)]
	// [EN] NUM_LOGGED_ACCELS: 16 - size of the ring buffer of logged acceleration samples for weapon turning offsets (original trailing comment translated). / [RU] NUM_LOGGED_ACCELS: 16 — размер кольцевого буфера выборок ускорения для смещения поворота оружия (перевод оригинального комментария).
	static const int		NUM_LOGGED_ACCELS = 16;			// for weapon turning angle offsets
	// [EN] loggedAccel: ring buffer of recent acceleration samples indexed by currentLoggedAccel & 15 (original trailing comment translated). / [RU] loggedAccel: кольцевой буфер последних выборок ускорения с индексом currentLoggedAccel & 15 (перевод оригинального комментария).
	loggedAccel_t			loggedAccel[NUM_LOGGED_ACCELS];	// [currentLoggedAccel & (NUM_LOGGED_ACCELS-1)]
	// [EN] currentLoggedAccel: write index into loggedAccel ring buffer. / [RU] currentLoggedAccel: индекс записи в кольцевой буфер loggedAccel.
	int						currentLoggedAccel;

	// [EN] Existing comment translation: "if there is a focusGUIent, the attack button will be changed into mouse clicks" - when a GUI entity is focused the attack/use input clicks GUI buttons instead of firing. / [RU] Перевод существующего комментария: «если есть focusGUIent, кнопка атаки превращается в клики мыши» — при фокусе на GUI-сущности атака/использование кликает по кнопкам GUI вместо стрельбы.
	// if there is a focusGUIent, the attack button will be changed into mouse clicks
	// [EN] focusGUIent: world entity whose GUI (hud/gui/gui2/gui3) currently has player focus, or NULL. / [RU] focusGUIent: мировая сущность, чей GUI (hud/gui/gui2/gui3) сейчас в фокусе игрока, или NULL.
	idEntity *				focusGUIent;
	// [EN] focusUI: the focused idUserInterface of focusGUIent (original trailing comment translated). / [RU] focusUI: фокусный idUserInterface сущности focusGUIent (перевод оригинального комментария).
	idUserInterface *		focusUI;				// focusGUIent->renderEntity.gui, gui2, or gui3
	// [EN] focusCharacter: nearby idAI monster/NPC the player is currently focusing on (for talk/interaction prompts). / [RU] focusCharacter: ближайший монстр/NPC idAI, на которого смотрит игрок (для подсказок разговора/взаимодействия).
	idAI *					focusCharacter;
	// [EN] talkCursor: talk/interaction cursor state for focusCharacter (original trailing comment translated: 0 can't talk/dead, 1 ready, 2 busy). / [RU] talkCursor: состояние курсора разговора/взаимодействия для focusCharacter (перевод оригинального комментария: 0 нельзя/мёртв, 1 готов, 2 занят).
	int						talkCursor;				// show the state of the focusCharacter (0 == can't talk/dead, 1 == ready to talk, 2 == busy talking)
	// [EN] focusTime: gameLocal.time (ms) until which the current focus target remains valid. / [RU] focusTime: gameLocal.time (мс), до которого текущая цель фокуса остаётся действительной.
	int						focusTime;
	// [EN] focusVehicle: idAFEntity_Vehicle currently focused/driven by the player, or NULL. / [RU] focusVehicle: техника idAFEntity_Vehicle, на которой фокус/которой управляет игрок, или NULL.
	idAFEntity_Vehicle *	focusVehicle;
	// [EN] cursor: GUI cursor/screen user interface shown while interacting with focused UI/vehicle. / [RU] cursor: экранный курсор/GUI-интерфейс, показываемый при работе с фокусным UI/техникой.
	idUserInterface *		cursor;

	// [EN] Existing comment translation: "full screen guis track mouse movements directly" - oldMouseX/Y store previous full-screen mouse position for delta routing. / [RU] Перевод существующего комментария: «полноэкранные GUI отслеживают движение мыши напрямую» — oldMouseX/Y хранят прошлую позицию мыши для передачи дельты.
	// full screen guis track mouse movements directly
	// [EN] oldMouseX: previous mouse X coordinate forwarded to full-screen GUIs. / [RU] oldMouseX: прошлая координата X мыши для полноэкранных GUI.
	int						oldMouseX;
	// [EN] oldMouseY: previous mouse Y coordinate forwarded to full-screen GUIs. / [RU] oldMouseY: прошлая координата Y мыши для полноэкранных GUI.
	int						oldMouseY;

	// [EN] pdaAudio: sound shader/name of the currently playing PDA audio log. / [RU] pdaAudio: имя/шейдер звука текущего аудио-лога PDA.
	idStr					pdaAudio;
	// [EN] pdaVideo: video decl name of the currently playing PDA video. / [RU] pdaVideo: имя видео-декларации текущего видео PDA.
	idStr					pdaVideo;
	// [EN] pdaVideoWave: audio wave/sound name paired with the current PDA video. / [RU] pdaVideoWave: имя звуковой волны/звука текущего видео PDA.
	idStr					pdaVideoWave;

	// [EN] tipUp: true while a HUD tip is visible. / [RU] tipUp: true пока подсказка HUD видима.
	bool					tipUp;
	// [EN] objectiveUp: true while the HUD objective popup is visible. / [RU] objectiveUp: true пока всплывающая цель HUD видима.
	bool					objectiveUp;

	// [EN] lastDamageDef: damageDef index/name id of the last damage received (for view/feedback). / [RU] lastDamageDef: индекс/имя damageDef последнего полученного урона (для вида/feedback).
	int						lastDamageDef;
	// [EN] lastDamageDir: world direction of the last damage (view kick/armor feedback). / [RU] lastDamageDir: мировое направление последнего урона (толчок вида/броня).
	idVec3					lastDamageDir;
	// [EN] lastDamageLocation: hit location/joint index of the last damage (head/limb feedback). / [RU] lastDamageLocation: локация/индекс сустава последнего урона (голова/конечности).
	int						lastDamageLocation;
	// [EN] smoothedFrame: frame number for which smoothedOrigin/Angles were computed (MP visual smoothing). / [RU] smoothedFrame: номер кадра, для которого вычислены smoothedOrigin/Angles (MP-сглаживание).
	int						smoothedFrame;
	// [EN] smoothedOriginUpdated: true when smoothedOrigin was updated this frame. / [RU] smoothedOriginUpdated: true когда smoothedOrigin обновлён в этом кадре.
	bool					smoothedOriginUpdated;
	// [EN] smoothedOrigin: interpolated visual origin for smooth multiplayer movement rendering. / [RU] smoothedOrigin: интерполированный визуальный origin для плавной отрисовки движения в MP.
	idVec3					smoothedOrigin;
	// [EN] smoothedAngles: interpolated visual view angles for smooth multiplayer rendering. / [RU] smoothedAngles: интерполированные визуальные углы вида для плавной отрисовки в MP.
	idAngles				smoothedAngles;

	// [EN] Existing comment translation: "mp" - multiplayer private fields below. / [RU] Перевод существующего комментария: «mp» — приватные многопользовательские поля ниже.
	// mp
	// [EN] ready: userInfo ready-up flag (MP ready state; original trailing comment translated). / [RU] ready: флаг готовности из userInfo (MP ready; перевод оригинального комментария).
	bool					ready;					// from userInfo
	// [EN] respawning: true while inside SpawnToPoint for telefrag checks (original trailing comment translated). / [RU] respawning: true во время SpawnToPoint для проверки телефрага (перевод оригинального комментария).
	bool					respawning;				// set to true while in SpawnToPoint for telefrag checks
	// [EN] leader: leader flag for sudden-death/last-man logic (original trailing comment translated). / [RU] leader: флаг лидера для логики sudden-death/last-man (перевод оригинального комментария).
	bool					leader;					// for sudden death situations
	// [EN] lastSpectateChange: gameLocal.time (ms) of the last spectator target change (throttles cycling). / [RU] lastSpectateChange: gameLocal.time (мс) последней смены наблюдаемого (ограничение переключения).
	int						lastSpectateChange;
	// [EN] lastTeleFX: gameLocal.time (ms) when the last teleport FX was played. / [RU] lastTeleFX: gameLocal.time (мс) последнего эффекта телепорта.
	int						lastTeleFX;
	// [EN] lastSnapshotSequence: last received snapshot sequence number, used to detect client state hitches (original trailing comment translated). / [RU] lastSnapshotSequence: номер последнего полученного снимка, для обнаружения сбоев состояния клиента (перевод оригинального комментария).
	unsigned int			lastSnapshotSequence;	// track state hitches on clients
	// [EN] weaponCatchup: true when the weapon must be raised silently after a client state catch-up (original trailing comment translated). / [RU] weaponCatchup: true когда оружие нужно поднять без анимации после догоняющего обновления клиента (перевод оригинального комментария).
	bool					weaponCatchup;			// raise up the weapon silently ( state catchups )
	// [EN] MPAim: player/client number currently aimed at (MP aim highlight; original trailing comment translated). / [RU] MPAim: номер игрока/клиента, на которого сейчас наведён прицел (MP-подсветка; перевод оригинального комментария).
	int						MPAim;					// player num in aim
	// [EN] lastMPAim: previous MPAim value to detect aim changes. / [RU] lastMPAim: прошлое значение MPAim для обнаружения смены цели.
	int						lastMPAim;
	// [EN] lastMPAimTime: gameLocal.time (ms) when MPAim last changed (original trailing comment translated). / [RU] lastMPAimTime: gameLocal.time (мс) последней смены MPAim (перевод оригинального комментария).
	int						lastMPAimTime;			// last time the aim changed
	// [EN] MPAimFadeTime: gameLocal.time (ms) for the aim-name GUI fade-out (original trailing comment translated). / [RU] MPAimFadeTime: gameLocal.time (мс) затухания GUI имени цели (перевод оригинального комментария).
	int						MPAimFadeTime;			// for GUI fade
	// [EN] MPAimHighlight: true while the aimed player name should be highlighted on the HUD. / [RU] MPAimHighlight: true пока имя цели подсвечивается в HUD.
	bool					MPAimHighlight;
	// [EN] isTelefragged: true when this player died by telefrag (for proper obituaries; original trailing comment translated). / [RU] isTelefragged: true когда игрок погиб от телефрага (для правильного obituary; перевод оригинального комментария).
	bool					isTelefragged;			// proper obituaries

	// [EN] playerIcon: idPlayerIcon helper that draws/updates the MP icon (name/health/status) above this player. / [RU] playerIcon: помощник idPlayerIcon, рисующий/обновляющий MP-иконку (имя/здоровье/статус) над игроком.
	idPlayerIcon			playerIcon;

	// [EN] selfSmooth: true when local visual self-smoothing/interpolation is active (MP). / [RU] selfSmooth: true когда активно локальное сглаживание/интерполяция вида (MP).
	bool					selfSmooth;

	// [EN] LookAtKiller: rotates the death camera/view toward the killer/inflictor when the player dies. / [RU] LookAtKiller: поворачивает предсмертную камеру/вид к убийце/источнику урона при смерти игрока.
	void					LookAtKiller( idEntity *inflictor, idEntity *attacker );

	// [EN] StopFiring: clears AI_ATTACK_HELD/AI_WEAPON_FIRED/AI_RELOAD and ends the weapon's attack. / [RU] StopFiring: сбрасывает AI_ATTACK_HELD/AI_WEAPON_FIRED/AI_RELOAD и завершает атаку оружия.
	void					StopFiring( void );
	// [EN] FireWeapon: attempts to fire the current weapon (handles edit-entity selection, hidden weapon, private camera, ammo/ready checks, calls weapon Attack). / [RU] FireWeapon: пытается выстрелить из текущего оружия (выбор сущностей в edit-режиме, скрытое оружие, приватная камера, проверка патронов/готовности, вызов Attack).
	void					FireWeapon( void );
	// [EN] Weapon_Combat: normal gameplay weapon controls per tick: attack press/hold/reload, weapon switch inputs, raising/lowering, firing; main combat input handler. / [RU] Weapon_Combat: обычное управление оружием за тик: нажатие/удержание атаки, перезарядка, ввод смены оружия, подъём/опускание, выстрел; основной обработчик боевого ввода.
	void					Weapon_Combat( void );
	// [EN] Weapon_NPC: weapon handling while the player is under NPC/scripted control (e.g. possessed, cinematic, no normal combat input), keeping weapon state consistent. / [RU] Weapon_NPC: управление оружием при NPC/скриптовом контроле игрока (одержимость/катсцена/без обычного боевого ввода), поддержание состояния оружия.
	void					Weapon_NPC( void );
	// [EN] Weapon_GUI: weapon handling while interacting with a GUI/PDA/vehicle: attack button becomes GUI clicks and the weapon is lowered. / [RU] Weapon_GUI: управление оружием при работе с GUI/PDA/техникой: кнопка атаки превращается в клики GUI, оружие опускается.
	void					Weapon_GUI( void );
	// [EN] UpdateWeapon: weapon state machine each tic: current/ideal slot switch, lower/raise timing, weaponCatchup, enabled/GUI/vehicle restrictions, viewmodel visibility. / [RU] UpdateWeapon: конечный автомат оружия каждый тик: переключение current/ideal, тайминг опускания/подъёма, weaponCatchup, ограничения enabled/GUI/техники, видимость модели.
	void					UpdateWeapon( void );
	// [EN] UpdateSpectating: updates spectator mode each tic: free-fly/cycle input, view origin, target validity, HUD/scoreboard state. / [RU] UpdateSpectating: обновляет режим наблюдателя каждый тик: ввод свободного полёта/переключения, origin вида, валидность цели, HUD/табло.
	void					UpdateSpectating( void );
	// [EN] SpectateFreeFly: moves the spectator camera freely (or follows when not force); original trailing comment translated: force ignores the timeout when the followed player is no longer valid. / [RU] SpectateFreeFly: двигает камеру наблюдателя свободно (или следует за игроком без force); перевод оригинального комментария: force игнорирует таймаут, когда наблюдаемый игрок больше невалиден.
	void					SpectateFreeFly( bool force );	// ignore the timeout to force when followed spec is no longer valid
	// [EN] SpectateCycle: switches the spectator to the next valid player/target. / [RU] SpectateCycle: переключает наблюдателя на следующего подходящего игрока/цель.
	void					SpectateCycle( void );
	// [EN] GunTurningOffset: computes weapon viewmodel angular offset from loggedViewAngles to simulate weapon lag when turning. / [RU] GunTurningOffset: вычисляет угловое смещение модели оружия по loggedViewAngles, имитируя запаздывание при повороте.
	idAngles				GunTurningOffset( void );
	// [EN] GunAcceleratingOffset: computes weapon viewmodel positional offset from loggedAccel (running/strafe lag). / [RU] GunAcceleratingOffset: вычисляет позиционное смещение модели оружия по loggedAccel (инерция бега/стрейфа).
	idVec3					GunAcceleratingOffset( void );

	// [EN] UseObjects: traces from the view to use/activate the entity in front of the player (doors, buttons, items, vehicles, GUIs, PDAs), sending EV_Activate/use events. / [RU] UseObjects: трассирует из вида для использования/активации сущности перед игроком (двери, кнопки, предметы, техника, GUI, PDA), отправляя EV_Activate/use.
	void					UseObjects( void );
	// [EN] CrashLand: handles landing impact from oldOrigin/oldVelocity: fall damage, landing sound, view bob/deflection, leg state; called when player hits floor/ceiling. / [RU] CrashLand: обрабатывает удар при приземлении по oldOrigin/oldVelocity: урон от падения, звук, покачивание/отклонение вида, состояние ног; вызывается при касании пола/потолка.
	void					CrashLand( const idVec3 &oldOrigin, const idVec3 &oldVelocity );
	// [EN] BobCycle: advances head-bob phase from horizontal velocity (minus push velocity) and triggers footstep sounds/view bob offsets. / [RU] BobCycle: продвигает фазу покачивания по горизонтальной скорости (минус скорость платформы) и запускает звуки шагов/смещения вида.
	void					BobCycle( const idVec3 &pushVelocity );
	// [EN] UpdateViewAngles: updates viewAngles from cmdAngles/deltaViewAngles, applies pitch clamp and vehicle/focus/mover constraints. / [RU] UpdateViewAngles: обновляет viewAngles из cmdAngles/deltaViewAngles, ограничивает наклон и учитывает ограничения техники/фокуса/mover.
	void					UpdateViewAngles( void );
	// [EN] EvaluateControls: converts usercmd buttons/move values/impulses into movement input, buttonMask, run/crouch/jump states and handles edge-triggered actions. / [RU] EvaluateControls: преобразует кнопки/движение/импульсы usercmd во ввод движения, buttonMask, состояния бега/приседа/прыжка и обрабатывает действия по нажатию.
	void					EvaluateControls( void );
	// [EN] AdjustSpeed: adjusts the player's movement speed based on walking/running, crouch, zoom, stamina, influence and powerup modifiers. / [RU] AdjustSpeed: корректирует скорость движения игрока с учётом ходьбы/бега, приседа, зума, выносливости, влияния и модификаторов powerup.
	void					AdjustSpeed( void );
	// [EN] AdjustBodyAngles: computes leg/body yaw and view bob angles to match the view and movement direction. / [RU] AdjustBodyAngles: вычисляет yaw ног/тела и углы покачивания вида под направление взгляда и движения.
	void					AdjustBodyAngles( void );
	// [EN] InitAASLocation: initializes the aasLocation tracking list/entries for all loaded AAS instances so AI can query the player's AAS position. / [RU] InitAASLocation: инициализирует список/записи aasLocation для всех загруженных AAS, чтобы ИИ мог запрашивать AAS-позицию игрока.
	void					InitAASLocation( void );
	// [EN] SetAASLocation: updates cached aasLocation entries (areaNum/pos) for the player's current origin. / [RU] SetAASLocation: обновляет кэшированные записи aasLocation (areaNum/pos) для текущего origin игрока.
	void					SetAASLocation( void );
	// [EN] Move: executes one movement step for the player: builds final usercmd, runs player physics (walk/crouch/jump/water/ladder/noclip), updates view origin/bob/step-up. / [RU] Move: выполняет один шаг движения игрока: формирует итоговый usercmd, запускает физику игрока (ходьба/присед/прыжок/вода/лестница/noclip), обновляет origin вида/покачивание/ступени.
	void					Move( void );
	// [EN] UpdatePowerUps: expires timed powerups, updates powerUpSkin, and applies/removes their stat modifiers each frame. / [RU] UpdatePowerUps: истекает срочные powerup'ы, обновляет powerUpSkin и применяет/снимает их модификаторы статов каждый кадр.
	void					UpdatePowerUps( void );
	// [EN] UpdateDeathSkin: updates the death/ghost skin effect state and timing; state_hitch triggers an immediate refresh after a snapshot hitch. / [RU] UpdateDeathSkin: обновляет состояние/тайминг предсмертной кожи/призрачного вида; state_hitch вызывает немедленное обновление после сбоя снимков.
	void					UpdateDeathSkin( bool state_hitch );
	// [EN] ClearPowerup: deactivates a single powerup index i (clears bit, end time, and related skin/stats). / [RU] ClearPowerup: отключает один powerup с индексом i (снимает бит, время окончания и связанную кожу/статы).
	void					ClearPowerup( int i );
	// [EN] SetSpectateOrigin: places the spectator camera/view at a valid free-fly origin (e.g. player start/current view). / [RU] SetSpectateOrigin: размещает камеру наблюдателя в корректном origin свободного полёта (старт/текущий вид).
	void					SetSpectateOrigin( void );

	// [EN] ClearFocus: clears focusCharacter/focusGUIent/focusUI/focusVehicle and resets talkCursor to 0. / [RU] ClearFocus: очищает focusCharacter/focusGUIent/focusUI/focusVehicle и сбрасывает talkCursor в 0.
	void					ClearFocus( void );
	// [EN] UpdateFocus: traces around the player view to find interactive GUIs, NPCs or vehicles; sets focus pointers/talkCursor and sends mouse-move events to focused GUIs. / [RU] UpdateFocus: трассирует вокруг вида игрока в поисках интерактивных GUI, NPC или техники; задаёт указатели фокуса/talkCursor и шлёт события мыши фокусным GUI.
	void					UpdateFocus( void );
	// [EN] UpdateLocation: looks up the idLocationEntity at the player's eye position and writes its localized location name (or default) into the HUD "location" string. / [RU] UpdateLocation: ищет idLocationEntity в позиции глаз игрока и пишет локализованное имя локации (или стандартное) в строку HUD "location".
	void					UpdateLocation( void );
	// [EN] ActiveGui: returns the currently active GUI interface (HUD, focused GUI, PDA/objective system) for input routing/drawing. / [RU] ActiveGui: возвращает текущий активный GUI-интерфейс (HUD, фокусный GUI, PDA/система целей) для маршрутизации ввода/отрисовки.
	idUserInterface *		ActiveGui( void );
	// [EN] UpdatePDAInfo: fills the PDA GUI state with current PDA/email/video/audio lists, viewed flags and text; updatePDASel also updates selected entries. / [RU] UpdatePDAInfo: заполняет состояние GUI PDA текущими списками PDA/писем/видео/аудио, флагами просмотра и текстом; updatePDASel также обновляет выбранные элементы.
	void					UpdatePDAInfo( bool updatePDASel );
	// [EN] AddGuiPDAData: appends entries of dataType (emails/videos/audio) from the idDeclPDA src to the named GUI list and returns the number added. / [RU] AddGuiPDAData: добавляет записи типа dataType (письма/видео/аудио) из idDeclPDA src в указанный список GUI и возвращает число добавленных.
	int						AddGuiPDAData( const declType_t dataType, const char *listName, const idDeclPDA *src, idUserInterface *gui );
	// [EN] ExtractEmailInfo: scans email text for a marker/keyword (scan) and outputs the extracted substring (e.g. security code) into out. / [RU] ExtractEmailInfo: ищет в тексте письма маркер/ключевое слово (scan) и выводит извлечённую подстроку (например код доступа) в out.
	void					ExtractEmailInfo( const idStr &email, const char *scan, idStr &out );
	// [EN] UpdateObjectiveInfo: updates the objective/PDA GUI state with the current objective list (objectiveNames) and completed status. / [RU] UpdateObjectiveInfo: обновляет состояние GUI целей/PDA текущим списком целей (objectiveNames) и статусом выполнения.
	void					UpdateObjectiveInfo( void );

	// [EN] UseVehicle: handles entering/exiting/driving the focused vehicle (focusVehicle) and forwards movement/view/attack input to it. / [RU] UseVehicle: обрабатывает вход/выход/управление фокусной техникой (focusVehicle) и передаёт ей ввод движения/вида/атаки.
	void					UseVehicle( void );

	// [EN] Event_GetButtons: script event returning usercmd.buttons (current button bitmask). / [RU] Event_GetButtons: скриптовое событие, возвращающее usercmd.buttons (текущую маску кнопок).
	void					Event_GetButtons( void );
	// [EN] Event_GetMove: script event returning vector (forwardmove, rightmove, upmove) from usercmd. / [RU] Event_GetMove: скриптовое событие, возвращающее вектор (forwardmove, rightmove, upmove) из usercmd.
	void					Event_GetMove( void );
	// [EN] Event_GetViewAngles: script event returning viewAngles as a vector (pitch, yaw, roll). / [RU] Event_GetViewAngles: скриптовое событие, возвращающее viewAngles как вектор (pitch, yaw, roll).
	void					Event_GetViewAngles( void );
	// [EN] Event_StopFxFov: script event stopping the scripted FOV zoom effect (fxFov = false, zoom reset). / [RU] Event_StopFxFov: скриптовое событие остановки сценарного эффекта FOV (fxFov = false, сброс зума).
	void					Event_StopFxFov( void );
	// [EN] Event_EnableWeapon: re-enables player weapon usage (weaponEnabled = true, raises weapon). / [RU] Event_EnableWeapon: снова разрешает использование оружия (weaponEnabled = true, поднимает оружие).
	void					Event_EnableWeapon( void );
	// [EN] Event_DisableWeapon: disables weapon usage (weaponEnabled = false, lowers/stops weapon). / [RU] Event_DisableWeapon: запрещает использование оружия (weaponEnabled = false, опускает/останавливает оружие).
	void					Event_DisableWeapon( void );
	// [EN] Event_GetCurrentWeapon: script event returning currentWeapon slot index/name? returns current weapon slot. / [RU] Event_GetCurrentWeapon: скриптовое событие, возвращающее слот currentWeapon.
	void					Event_GetCurrentWeapon( void );
	// [EN] Event_GetPreviousWeapon: script event returning previousWeapon slot index. / [RU] Event_GetPreviousWeapon: скриптовое событие, возвращающее слот previousWeapon.
	void					Event_GetPreviousWeapon( void );
	// [EN] Event_SelectWeapon: script event selecting a weapon by name (resolves slot and calls SelectWeapon with force). / [RU] Event_SelectWeapon: скриптовое событие выбора оружия по имени (находит слот и вызывает SelectWeapon с force).
	void					Event_SelectWeapon( const char *weaponName );
	// [EN] Event_GetWeaponEntity: script event returning the weapon entity pointer (idWeapon). / [RU] Event_GetWeaponEntity: скриптовое событие, возвращающее указатель сущности оружия (idWeapon).
	void					Event_GetWeaponEntity( void );
	// [EN] Event_OpenPDA: script event opening the PDA/objective system GUI. / [RU] Event_OpenPDA: скриптовое событие открытия GUI PDA/системы целей.
	void					Event_OpenPDA( void );
	// [EN] Event_PDAAvailable: declared in the header but has NO definition and is not registered in Player.cpp's event table in this tree (dead declaration). / [RU] Event_PDAAvailable: объявлен в заголовке, но НЕ имеет определения и не зарегистрирован в таблице событий Player.cpp в этом дереве (мёртвое объявление).
	void					Event_PDAAvailable( void );
	// [EN] Event_InPDA: script event returning whether the PDA/objective system is currently open (int/bool). / [RU] Event_InPDA: скриптовое событие, возвращающее, открыт ли сейчас PDA/система целей (int/bool).
	void					Event_InPDA( void );
	// [EN] Event_ExitTeleporter: script event finishing the teleporter exit (moves player to exit destination/clears teleportEntity and view). / [RU] Event_ExitTeleporter: скриптовое событие завершения выхода из телепорта (перенос игрока к выходу, очистка teleportEntity и вида).
	void					Event_ExitTeleporter( void );
	// [EN] Event_HideTip: script event hiding the current HUD tip. / [RU] Event_HideTip: скриптовое событие скрытия текущей подсказки HUD.
	void					Event_HideTip( void );
	// [EN] Event_LevelTrigger: activates (via EV_Activate) every stored inventory.levelTriggers entity matching the current map name. / [RU] Event_LevelTrigger: активирует (через EV_Activate) все сохранённые сущности inventory.levelTriggers, совпадающие с именем текущей карты.
	void					Event_LevelTrigger( void );
	// [EN] Event_Gibbed: script/event hook for gibbish death, but the implementation in Player.cpp is empty in this tree. / [RU] Event_Gibbed: скриптовый/событийный хук для смерти с гиббсами, но реализация в Player.cpp в этом дереве пуста.
	void					Event_Gibbed( void );
	// [EN] Event_GetIdealWeapon: script event returning the entityDef name of idealWeapon (def_weapon%d) or empty string. / [RU] Event_GetIdealWeapon: скриптовое событие, возвращающее имя entityDef для idealWeapon (def_weapon%d) или пустую строку.
	void					Event_GetIdealWeapon( void );
};

// [EN] IsReady inline definition: returns ready || forcedReady (MP ready-up state). / [RU] Inline-определение IsReady: возвращает ready || forcedReady (состояние готовности в MP).
ID_INLINE bool idPlayer::IsReady( void ) {
	// [EN] Return whether the player is ready. / [RU] Вернуть, готов ли игрок.
	return ready || forcedReady;
}

// [EN] IsRespawning inline definition: returns respawning (true while inside SpawnToPoint for telefrag checks). / [RU] Inline-определение IsRespawning: возвращает respawning (true внутри SpawnToPoint для проверки телефрага).
ID_INLINE bool idPlayer::IsRespawning( void ) {
	// [EN] Return respawning flag. / [RU] Вернуть флаг respawning.
	return respawning;
}

// [EN] GetPlayerPhysics inline definition: returns &physicsObj (idPhysics_Player), not generic GetPhysics(). / [RU] Inline-определение GetPlayerPhysics: возвращает &physicsObj (idPhysics_Player), а не общий GetPhysics().
ID_INLINE idPhysics* idPlayer::GetPlayerPhysics( void ) {
	// [EN] Return pointer to concrete player physics object. / [RU] Вернуть указатель на конкретную физику игрока.
	return &physicsObj;
}

// [EN] IsInTeleport inline definition: true while teleportEntity is non-NULL. / [RU] Inline-определение IsInTeleport: true пока teleportEntity не NULL.
ID_INLINE bool idPlayer::IsInTeleport( void ) {
	// [EN] Return whether a teleport entity is active. / [RU] Вернуть, активна ли сущность телепорта.
	return ( teleportEntity.GetEntity() != NULL );
}

// [EN] SetLeader inline definition: stores the leader flag (sudden-death/LMS). / [RU] Inline-определение SetLeader: сохраняет флаг лидера (sudden-death/LMS).
ID_INLINE void idPlayer::SetLeader( bool lead ) {
	// [EN] Assign leader. / [RU] Присвоить лидерство.
	leader = lead;
}

// [EN] IsLeader inline definition: returns leader flag. / [RU] Inline-определение IsLeader: возвращает флаг лидера.
ID_INLINE bool idPlayer::IsLeader( void ) {
	// [EN] Return leader flag. / [RU] Вернуть флаг лидера.
	return leader;
}

// [EN] SelfSmooth inline definition: returns selfSmooth flag (MP visual self-smoothing). / [RU] Inline-определение SelfSmooth: возвращает флаг selfSmooth (MP-сглаживание вида).
ID_INLINE bool idPlayer::SelfSmooth( void ) {
	// [EN] Return selfSmooth. / [RU] Вернуть selfSmooth.
	return selfSmooth;
}

// [EN] SetSelfSmooth inline definition: sets selfSmooth flag. / [RU] Inline-определение SetSelfSmooth: задаёт флаг selfSmooth.
ID_INLINE void idPlayer::SetSelfSmooth( bool b ) {
	// [EN] Assign selfSmooth. / [RU] Присвоить selfSmooth.
	selfSmooth = b;
}

// [EN] End of Player.h include guard (closes __GAME_PLAYER_H__). / [RU] Конец защиты включения Player.h (закрывает __GAME_PLAYER_H__).
#endif /* !__GAME_PLAYER_H__ */

