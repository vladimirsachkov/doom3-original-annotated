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

// [EN] Precompiled header for speed; it must come first in every .cpp file.
// [RU] Предкомпилированный заголовок для ускорения сборки; должен идти первым в каждом .cpp.
#include "../../idlib/precompiled.h"
// [EN] hdrstop: tells the compiler where the precompiled header part ends.
// [RU] hdrstop: указывает компилятору, где заканчивается часть с предкомпилированным заголовком.
#pragma hdrstop

// [EN] The game's main header: entity classes, gameLocal and all game types.
// [RU] Главный заголовок игры: классы сущностей, gameLocal и все игровые типы.
#include "../Game_local.h"

// [EN] In debug builds the version string gets a "-debug" suffix.
// [RU] В отладочной сборке к строке версии добавляется суффикс "-debug".
#if defined( _DEBUG )
// [EN] BUILD_DEBUG: compiler-dependent suffix of the build.
// [RU] BUILD_DEBUG: суффикс сборки, зависящий от режима компиляции.
	#define	BUILD_DEBUG	"-debug"
#else
// [EN] Release build: no suffix beyond "-release".
// [RU] Релизная сборка: суффикс "-release".
	#define	BUILD_DEBUG "-release"
#endif

// [EN] Every game cvar is declared here (this file is the single registry). The header SysCvar.h exposes them as extern.
// [RU] Здесь объявляются все cvars игры (этот файл — единый реестр). Заголовок SysCvar.h открывает их как extern.
/*

All game cvars should be defined here.

*/

// [EN] si_gameTypeArgs: string names of the game types, indexed like si_gameType.
// [RU] si_gameTypeArgs: строковые имена типов игры, индексированные так же, как si_gameType.
const char *si_gameTypeArgs[]		= { "singleplayer", "deathmatch", "Tourney", "Team DM", "Last Man", NULL };
// [EN] si_readyArgs: strings for the "ready" state in multiplayer.
// [RU] si_readyArgs: строки состояния готовности в сетевой игре.
const char *si_readyArgs[]			= { "Not Ready", "Ready", NULL }; 
// [EN] si_spectateArgs: strings for play/spectate choice.
// [RU] si_spectateArgs: строки выбора «играть/наблюдать».
const char *si_spectateArgs[]		= { "Play", "Spectate", NULL };

// [EN] ui_skinArgs: skins selectable in the UI, indexed by the ui_skin cvar.
// [RU] ui_skinArgs: скины, выбираемые в интерфейсе, индексированные cvar'ом ui_skin.
const char *ui_skinArgs[]			= { "skins/characters/player/marine_mp", "skins/characters/player/marine_mp_red", "skins/characters/player/marine_mp_blue", "skins/characters/player/marine_mp_green", "skins/characters/player/marine_mp_yellow", NULL };
// [EN] ui_teamArgs: team names selectable in the UI.
// [RU] ui_teamArgs: имена команд, выбираемые в интерфейсе.
const char *ui_teamArgs[]			= { "Red", "Blue", NULL }; 

// [EN] gameVersion_s: tiny helper that builds the version string at static-init time.
// [RU] gameVersion_s: крошечный помощник, который собирает строку версии при статической инициализации.
struct gameVersion_s {
// [EN] Constructor: formats "engine.build-debug buildstring date time" into string.
// [RU] Конструктор: форматирует "движок.сборка-debug строка_сборки дата время" в string.
	gameVersion_s( void ) { sprintf( string, "%s.%d%s %s %s", ENGINE_VERSION, BUILD_NUMBER, BUILD_DEBUG, BUILD_STRING, __DATE__, __TIME__ ); }
// [EN] string: buffer for the formatted version (at most 256 chars).
// [RU] string: буфер для отформатированной версии (не более 256 символов).
	char	string[256];
// [EN] gameVersion: the single global instance; its constructor runs before main().
// [RU] gameVersion: единственный глобальный экземпляр; его конструктор выполняется до main().
} gameVersion;

// [EN] g_version: version string, read-only (CVAR_ROM).
// [RU] g_version: строка версии, только для чтения (CVAR_ROM).
idCVar g_version(					"g_version",				gameVersion.string,	CVAR_GAME | CVAR_ROM, "game version" );

// noset vars
// [EN] gamename: game version shown in server info; not settable by the user.
// [RU] gamename: версия игры в информации о сервере; пользователь не может её менять.
idCVar gamename(					"gamename",					GAME_VERSION,	CVAR_GAME | CVAR_SERVERINFO | CVAR_ROM, "" );
// [EN] gamedate: compile date of the game library.
// [RU] gamedate: дата компиляции игровой библиотеки.
idCVar gamedate(					"gamedate",					__DATE__,		CVAR_GAME | CVAR_ROM, "" );

// server info
// [EN] si_name: name of the server (default "DOOM Server").
// [RU] si_name: имя сервера (по умолчанию "DOOM Server").
idCVar si_name(						"si_name",					"DOOM Server",	CVAR_GAME | CVAR_SERVERINFO | CVAR_ARCHIVE, "name of the server" );
// [EN] si_gameType: game type of the server; value is one of si_gameTypeArgs.
// [RU] si_gameType: тип игры сервера; значение из si_gameTypeArgs.
idCVar si_gameType(					"si_gameType",		si_gameTypeArgs[ 0 ],	CVAR_GAME | CVAR_SERVERINFO | CVAR_ARCHIVE, "game type - singleplayer, deathmatch, Tourney, Team DM or Last Man", si_gameTypeArgs, idCmdSystem::ArgCompletion_String<si_gameTypeArgs> );
// [EN] si_map: map the server plays next (default "game/mp/d3dm1").
// [RU] si_map: карта, которую сервер играет следующей (по умолчанию "game/mp/d3dm1").
idCVar si_map(						"si_map",					"game/mp/d3dm1",CVAR_GAME | CVAR_SERVERINFO | CVAR_ARCHIVE, "map to be played next on server", idCmdSystem::ArgCompletion_MapName );
// [EN] si_maxPlayers: player limit of the server (1..4).
// [RU] si_maxPlayers: лимит игроков на сервере (1..4).
idCVar si_maxPlayers(				"si_maxPlayers",			"4",			CVAR_GAME | CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_INTEGER, "max number of players allowed on the server", 1, 4 );
// [EN] si_fragLimit: frag limit of a match.
// [RU] si_fragLimit: лимит фрагов матча.
idCVar si_fragLimit(				"si_fragLimit",				"10",			CVAR_GAME | CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_INTEGER, "frag limit", 1, MP_PLAYER_MAXFRAGS );
// [EN] si_timeLimit: time limit of a match in minutes (0 = no limit, max 60).
// [RU] si_timeLimit: лимит времени матча в минутах (0 = без лимита, максимум 60).
idCVar si_timeLimit(				"si_timeLimit",				"10",			CVAR_GAME | CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_INTEGER, "time limit in minutes", 0, 60 );
// [EN] si_teamDamage: enable friendly fire within a team.
// [RU] si_teamDamage: включить урон своим по команде.
idCVar si_teamDamage(				"si_teamDamage",			"0",			CVAR_GAME | CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_BOOL, "enable team damage" );
// [EN] si_warmup: run a warmup round before the match.
// [RU] si_warmup: проводить разминку перед матчем.
idCVar si_warmup(					"si_warmup",				"0",			CVAR_GAME | CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_BOOL, "do pre-game warmup" );
// [EN] si_usePass: require a password from connecting clients.
// [RU] si_usePass: требовать пароль у подключающихся клиентов.
idCVar si_usePass(					"si_usePass",				"0",			CVAR_GAME | CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_BOOL, "enable client password checking" );
// [EN] si_pure: pure server mode; clients may not use modified data.
// [RU] si_pure: режим «чистого» сервера; клиенты не могут использовать изменённые данные.
idCVar si_pure(						"si_pure",					"1",			CVAR_GAME | CVAR_SERVERINFO | CVAR_BOOL, "server is pure and does not allow modified data" );
// [EN] si_spectators: allow spectators (otherwise all clients must play).
// [RU] si_spectators: разрешить наблюдателей (иначе все клиенты должны играть).
idCVar si_spectators(				"si_spectators",			"1",			CVAR_GAME | CVAR_SERVERINFO | CVAR_ARCHIVE | CVAR_BOOL, "allow spectators or require all clients to play" );
// [EN] si_serverURL: web page with information about the server and its admins.
// [RU] si_serverURL: веб-страница с информацией о сервере и его администраторах.
idCVar si_serverURL(				"si_serverURL",				"",				CVAR_GAME | CVAR_SERVERINFO | CVAR_ARCHIVE, "where to reach the server admins and get information about the server" );

// user info
// [EN] ui_name: player nickname.
// [RU] ui_name: ник игрока.
idCVar ui_name(						"ui_name",					"Player",		CVAR_GAME | CVAR_USERINFO | CVAR_ARCHIVE, "player name" );
// [EN] ui_skin: selected player skin; value is one of ui_skinArgs.
// [RU] ui_skin: выбранный скин игрока; значение из ui_skinArgs.
idCVar ui_skin(						"ui_skin",				ui_skinArgs[ 0 ],	CVAR_GAME | CVAR_USERINFO | CVAR_ARCHIVE, "player skin", ui_skinArgs, idCmdSystem::ArgCompletion_String<ui_skinArgs> );
// [EN] ui_team: selected team; value is one of ui_teamArgs.
// [RU] ui_team: выбранная команда; значение из ui_teamArgs.
idCVar ui_team(						"ui_team",				ui_teamArgs[ 0 ],	CVAR_GAME | CVAR_USERINFO | CVAR_ARCHIVE, "player team", ui_teamArgs, idCmdSystem::ArgCompletion_String<ui_teamArgs> ); 
// [EN] ui_autoSwitch: automatically switch to a better weapon.
// [RU] ui_autoSwitch: автоматически переключаться на лучшее оружие.
idCVar ui_autoSwitch(				"ui_autoSwitch",			"1",			CVAR_GAME | CVAR_USERINFO | CVAR_ARCHIVE | CVAR_BOOL, "auto switch weapon" );
// [EN] ui_autoReload: automatically reload the weapon.
// [RU] ui_autoReload: автоматически перезаряжать оружие.
idCVar ui_autoReload(				"ui_autoReload",			"1",			CVAR_GAME | CVAR_USERINFO | CVAR_ARCHIVE | CVAR_BOOL, "auto reload weapon" );
// [EN] ui_showGun: draw the first-person weapon model.
// [RU] ui_showGun: рисовать модель оружия от первого лица.
idCVar ui_showGun(					"ui_showGun",				"1",			CVAR_GAME | CVAR_USERINFO | CVAR_ARCHIVE | CVAR_BOOL, "show gun" );
// [EN] ui_ready: player is ready to start playing.
// [RU] ui_ready: игрок готов начать игру.
idCVar ui_ready(					"ui_ready",				si_readyArgs[ 0 ],	CVAR_GAME | CVAR_USERINFO, "player is ready to start playing", idCmdSystem::ArgCompletion_String<si_readyArgs> );
// [EN] ui_spectate: play or spectate.
// [RU] ui_spectate: играть или наблюдать.
idCVar ui_spectate(					"ui_spectate",		si_spectateArgs[ 0 ],	CVAR_GAME | CVAR_USERINFO, "play or spectate", idCmdSystem::ArgCompletion_String<si_spectateArgs> );
// [EN] ui_chat: player is chatting; read-only, set by the game while chat is open.
// [RU] ui_chat: игрок общается в чате; только для чтения, выставляется игрой, пока открыт чат.
idCVar ui_chat(						"ui_chat",					"0",			CVAR_GAME | CVAR_USERINFO | CVAR_BOOL | CVAR_ROM | CVAR_CHEAT, "player is chatting" );

// change anytime vars
// [EN] developer: master debug cvar; enables developer commands and diagnostics.
// [RU] developer: главный отладочный cvar; включает команды разработчика и диагностику.
idCVar developer(					"developer",				"0",			CVAR_GAME | CVAR_BOOL, "" );

// [EN] r_aspectRatio: forced view aspect ratio (0 = 4:3, 1 = 16:9, 2 = 16:10).
// [RU] r_aspectRatio: принудительное соотношение сторон обзора (0 = 4:3, 1 = 16:9, 2 = 16:10).
idCVar r_aspectRatio( 				"r_aspectRatio",			"0",			CVAR_RENDERER | CVAR_INTEGER | CVAR_ARCHIVE, "aspect ratio of view:\n0 = 4:3\n1 = 16:9\n2 = 16:10", 0, 2 );

// [EN] g_cinematic: while non-zero, entities not marked "cinematic 1" are not updated during cinematics.
// [RU] g_cinematic: пока не ноль, сущности без пометки "cinematic 1" не обновляются во время катсцен.
idCVar g_cinematic(					"g_cinematic",				"1",			CVAR_GAME | CVAR_BOOL, "skips updating entities that aren't marked 'cinematic' '1' during cinematics" );
// [EN] g_cinematicMaxSkipTime: seconds the game may run while skipping a cinematic (prevents a lock-up if it never ends).
// [RU] g_cinematicMaxSkipTime: сколько секунд игра может работать при пропуске катсцены (защита от зависания, если она не заканчивается).
idCVar g_cinematicMaxSkipTime(		"g_cinematicMaxSkipTime",	"600",			CVAR_GAME | CVAR_FLOAT, "# of seconds to allow game to run when skipping cinematic.  prevents lock-up when cinematic doesn't end.", 0, 3600 );

// [EN] g_muzzleFlash: show muzzle flashes.
// [RU] g_muzzleFlash: показывать вспышки выстрела.
idCVar g_muzzleFlash(				"g_muzzleFlash",			"1",			CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL, "show muzzle flashes" );
// [EN] g_projectileLights: projectiles cast dynamic lights.
// [RU] g_projectileLights: снаряды дают динамический свет.
idCVar g_projectileLights(			"g_projectileLights",		"1",			CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL, "show dynamic lights on projectiles" );
// [EN] g_bloodEffects: show blood splats, sprays and gibs.
// [RU] g_bloodEffects: показывать брызги крови, пятна и куски тел.
idCVar g_bloodEffects(				"g_bloodEffects",			"1",			CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL, "show blood splats, sprays and gibs" );
// [EN] g_doubleVision: show the double-vision effect when taking damage.
// [RU] g_doubleVision: показывать двоение в глазах при получении урона.
idCVar g_doubleVision(				"g_doubleVision",			"1",			CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL, "show double vision when taking damage" );
// [EN] g_monsters: if 0, monsters are spawned but do not think or act.
// [RU] g_monsters: если 0, монстры создаются, но не думают и не действуют.
idCVar g_monsters(					"g_monsters",				"1",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] g_decals: show decals such as bullet holes and blood marks.
// [RU] g_decals: показывать декали — следы пуль и кровь.
idCVar g_decals(					"g_decals",					"1",			CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL, "show decals such as bullet holes" );
// [EN] g_knockback: scale of the knockback force applied to entities.
// [RU] g_knockback: масштаб силы отбрасывания, применяемой к сущностям.
idCVar g_knockback(					"g_knockback",				"1000",			CVAR_GAME | CVAR_INTEGER, "" );
// [EN] g_skill: difficulty level of the current game (0 = easy ... 3 = nightmare).
// [RU] g_skill: уровень сложности текущей игры (0 = легко ... 3 = кошмар).
idCVar g_skill(						"g_skill",					"1",			CVAR_GAME | CVAR_INTEGER, "" );
// [EN] g_nightmare: if non-zero, nightmare mode is selectable.
// [RU] g_nightmare: если не ноль, режим кошмара доступен.
idCVar g_nightmare(					"g_nightmare",				"0",			CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL, "if nightmare mode is allowed" );
// [EN] g_gravity: gravity in game units per second squared (default from DEFAULT_GRAVITY_STRING).
// [RU] g_gravity: гравитация в игровых юнитах на секунду в квадрате (по умолчанию из DEFAULT_GRAVITY_STRING).
idCVar g_gravity(					"g_gravity",		DEFAULT_GRAVITY_STRING, CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_skipFX: skip special effects.
// [RU] g_skipFX: пропускать спецэффекты.
idCVar g_skipFX(					"g_skipFX",					"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] g_skipParticles: skip particle systems.
// [RU] g_skipParticles: пропускать системы частиц.
idCVar g_skipParticles(				"g_skipParticles",			"0",			CVAR_GAME | CVAR_BOOL, "" );

// [EN] g_disasm: dump compiled script bytecode to base/script/disasm.txt.
// [RU] g_disasm: выгружать байткод скомпилированных скриптов в base/script/disasm.txt.
idCVar g_disasm(					"g_disasm",					"0",			CVAR_GAME | CVAR_BOOL, "disassemble script into base/script/disasm.txt on the local drive when script is compiled" );
// [EN] g_debugBounds: warn about models whose bounds exceed 2048 units.
// [RU] g_debugBounds: предупреждать о моделях с габаритами больше 2048 юнитов.
idCVar g_debugBounds(				"g_debugBounds",			"0",			CVAR_GAME | CVAR_BOOL, "checks for models with bounds > 2048" );
// [EN] g_debugAnim: entity number whose animation state is printed (-1 = off).
// [RU] g_debugAnim: номер сущности, чья анимация печатается (-1 = выключено).
idCVar g_debugAnim(					"g_debugAnim",				"-1",			CVAR_GAME | CVAR_INTEGER, "displays information on which animations are playing on the specified entity number.  set to -1 to disable." );
// [EN] g_debugMove: draw movement information of physics objects.
// [RU] g_debugMove: рисовать информацию о движении физических объектов.
idCVar g_debugMove(					"g_debugMove",				"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] g_debugDamage: print damage calculations.
// [RU] g_debugDamage: печатать расчёт урона.
idCVar g_debugDamage(				"g_debugDamage",			"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] g_debugWeapon: print weapon state changes.
// [RU] g_debugWeapon: печатать смену состояний оружия.
idCVar g_debugWeapon(				"g_debugWeapon",			"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] g_debugScript: print script events.
// [RU] g_debugScript: печатать события скриптов.
idCVar g_debugScript(				"g_debugScript",			"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] g_debugMover: print mover events.
// [RU] g_debugMover: печатать события движущихся объектов.
idCVar g_debugMover(				"g_debugMover",				"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] g_debugTriggers: print trigger events.
// [RU] g_debugTriggers: печатать события триггеров.
idCVar g_debugTriggers(				"g_debugTriggers",			"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] g_debugCinematic: print cinematic events.
// [RU] g_debugCinematic: печатать события катсцен.
idCVar g_debugCinematic(			"g_debugCinematic",			"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] g_stopTime: freeze game time while non-zero.
// [RU] g_stopTime: замораживать игровое время, пока значение не ноль.
idCVar g_stopTime(					"g_stopTime",				"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] g_damageScale: multiplier applied to the final damage taken by the player.
// [RU] g_damageScale: множитель итогового урона, получаемого игроком.
idCVar g_damageScale(				"g_damageScale",			"1",			CVAR_GAME | CVAR_FLOAT | CVAR_ARCHIVE, "scale final damage on player by this factor" );
// [EN] g_armorProtection: fraction of damage absorbed by armor in single player.
// [RU] g_armorProtection: доля урона, поглощаемая бронёй в одиночной игре.
idCVar g_armorProtection(			"g_armorProtection",		"0.3",			CVAR_GAME | CVAR_FLOAT | CVAR_ARCHIVE, "armor takes this percentage of damage" );
// [EN] g_armorProtectionMP: same, for multiplayer.
// [RU] g_armorProtectionMP: то же для сетевой игры.
idCVar g_armorProtectionMP(			"g_armorProtectionMP",		"0.6",			CVAR_GAME | CVAR_FLOAT | CVAR_ARCHIVE, "armor takes this percentage of damage in mp" );
// [EN] g_useDynamicProtection: scale damage and armor dynamically to keep the player alive longer.
// [RU] g_useDynamicProtection: динамически масштабировать урон и броню, чтобы игрок дольше выживал.
idCVar g_useDynamicProtection(		"g_useDynamicProtection",	"1",			CVAR_GAME | CVAR_BOOL | CVAR_ARCHIVE, "scale damage and armor dynamically to keep the player alive more often" );
// [EN] g_healthTakeTime: how often (in some game-time unit) health is taken in nightmare mode.
// [RU] g_healthTakeTime: как часто отнимается здоровье в режиме кошмара.
idCVar g_healthTakeTime(			"g_healthTakeTime",			"5",			CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE, "how often to take health in nightmare mode" );
// [EN] g_healthTakeAmt: how much health is taken in nightmare mode.
// [RU] g_healthTakeAmt: сколько здоровья отнимается в режиме кошмара.
idCVar g_healthTakeAmt(				"g_healthTakeAmt",			"5",			CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE, "how much health to take in nightmare mode" );
// [EN] g_healthTakeLimit: health floor below which nightmare mode stops taking health.
// [RU] g_healthTakeLimit: нижний предел здоровья, ниже которого в кошмаре оно не отнимается.
idCVar g_healthTakeLimit(			"g_healthTakeLimit",		"25",			CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE, "how low can health get taken in nightmare mode" );



// [EN] g_showPVS: 0 = off, 1 = draw PVS, 2 = draw more detail.
// [RU] g_showPVS: 0 = выкл, 1 = рисовать PVS, 2 = рисовать подробнее.
idCVar g_showPVS(					"g_showPVS",				"0",			CVAR_GAME | CVAR_INTEGER, "", 0, 2 );
// [EN] g_showTargets: draw entities and their targets; hidden entities are grey.
// [RU] g_showTargets: рисовать сущности и их цели; скрытые сущности серые.
idCVar g_showTargets(				"g_showTargets",			"0",			CVAR_GAME | CVAR_BOOL, "draws entities and thier targets.  hidden entities are drawn grey." );
// [EN] g_showTriggers: draw triggers (orange) and their targets (green); disabled triggers are grey.
// [RU] g_showTriggers: рисовать триггеры (оранжевые) и их цели (зелёные); отключённые триггеры серые.
idCVar g_showTriggers(				"g_showTriggers",			"0",			CVAR_GAME | CVAR_BOOL, "draws trigger entities (orange) and thier targets (green).  disabled triggers are drawn grey." );
// [EN] g_showCollisionWorld: draw the world collision geometry.
// [RU] g_showCollisionWorld: рисовать геометрию столкновений мира.
idCVar g_showCollisionWorld(		"g_showCollisionWorld",		"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] g_showCollisionModels: draw collision models of entities.
// [RU] g_showCollisionModels: рисовать модели столкновений сущностей.
idCVar g_showCollisionModels(		"g_showCollisionModels",	"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] g_showCollisionTraces: draw collision traces.
// [RU] g_showCollisionTraces: рисовать трассы столкновений.
idCVar g_showCollisionTraces(		"g_showCollisionTraces",	"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] g_maxShowDistance: maximum distance for debug drawing.
// [RU] g_maxShowDistance: максимальная дальность отладочной отрисовки.
idCVar g_maxShowDistance(			"g_maxShowDistance",		"128",			CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_showEntityInfo: print the entity under the crosshair.
// [RU] g_showEntityInfo: печатать сущность под прицелом.
idCVar g_showEntityInfo(			"g_showEntityInfo",			"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] g_showviewpos: print the player view position.
// [RU] g_showviewpos: печатать позицию обзора игрока.
idCVar g_showviewpos(				"g_showviewpos",			"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] g_showcamerainfo: print the current camera frame during cinematics.
// [RU] g_showcamerainfo: печатать текущий кадр камеры во время катсцен.
idCVar g_showcamerainfo(			"g_showcamerainfo",			"0",			CVAR_GAME | CVAR_ARCHIVE, "displays the current frame # for the camera when playing cinematics" );
// [EN] g_showTestModelFrame: print animation and frame of test models.
// [RU] g_showTestModelFrame: печатать анимацию и кадр тестовых моделей.
idCVar g_showTestModelFrame(		"g_showTestModelFrame",		"0",			CVAR_GAME | CVAR_BOOL, "displays the current animation and frame # for testmodels" );
// [EN] g_showActiveEntities: draw boxes around thinking entities (yellow = dormant, green = active).
// [RU] g_showActiveEntities: рисовать рамки вокруг «думающих» сущностей (жёлтый = спящая, зелёный = активная).
idCVar g_showActiveEntities(		"g_showActiveEntities",		"0",			CVAR_GAME | CVAR_BOOL, "draws boxes around thinking entities.  dormant entities (outside of pvs) are drawn yellow.  non-dormant are green." );
// [EN] g_showEnemies: draw boxes around monsters that targeted the player.
// [RU] g_showEnemies: рисовать рамки вокруг монстров, нацеленных на игрока.
idCVar g_showEnemies(				"g_showEnemies",			"0",			CVAR_GAME | CVAR_BOOL, "draws boxes around monsters that have targeted the the player" );

// [EN] g_frametime: print timing information for each game frame.
// [RU] g_frametime: печатать тайминги каждого кадра игры.
idCVar g_frametime(					"g_frametime",				"0",			CVAR_GAME | CVAR_BOOL, "displays timing information for each game frame" );
// [EN] g_timeentities: show entities whose think function took longer than this many milliseconds.
// [RU] g_timeentities: показывать сущности, чья функция think заняла больше указанных миллисекунд.
idCVar g_timeentities(				"g_timeEntities",			"0",			CVAR_GAME | CVAR_FLOAT, "when non-zero, shows entities whose think functions exceeded the # of milliseconds specified" );
	
// [EN] ai_debugScript: show script calls of the monster with this entity number (-1 = off).
// [RU] ai_debugScript: показывать вызовы скриптов монстра с этим номером (-1 = выкл).
idCVar ai_debugScript(				"ai_debugScript",			"-1",			CVAR_GAME | CVAR_INTEGER, "displays script calls for the specified monster entity number" );
// [EN] ai_debugMove: draw monster movement information.
// [RU] ai_debugMove: рисовать информацию о движении монстров.
idCVar ai_debugMove(				"ai_debugMove",				"0",			CVAR_GAME | CVAR_BOOL, "draws movement information for monsters" );
// [EN] ai_debugTrajectory: draw trajectory tests of monsters.
// [RU] ai_debugTrajectory: рисовать тесты траекторий монстров.
idCVar ai_debugTrajectory(			"ai_debugTrajectory",		"0",			CVAR_GAME | CVAR_BOOL, "draws trajectory tests for monsters" );
// [EN] ai_testPredictPath: test path prediction.
// [RU] ai_testPredictPath: тестировать предсказание путей.
idCVar ai_testPredictPath(			"ai_testPredictPath",		"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] ai_showCombatNodes: draw attack cones of monsters.
// [RU] ai_showCombatNodes: рисовать конусы атаки монстров.
idCVar ai_showCombatNodes(			"ai_showCombatNodes",		"0",			CVAR_GAME | CVAR_BOOL, "draws attack cones for monsters" );
// [EN] ai_showPaths: draw path_* entities.
// [RU] ai_showPaths: рисовать сущности path_*.
idCVar ai_showPaths(				"ai_showPaths",				"0",			CVAR_GAME | CVAR_BOOL, "draws path_* entities" );
// [EN] ai_showObstacleAvoidance: draw obstacle avoidance (2 = also for the player).
// [RU] ai_showObstacleAvoidance: рисовать обход препятствий (2 = и для игрока).
idCVar ai_showObstacleAvoidance(	"ai_showObstacleAvoidance",	"0",			CVAR_GAME | CVAR_INTEGER, "draws obstacle avoidance information for monsters.  if 2, draws obstacles for player, as well", 0, 2, idCmdSystem::ArgCompletion_Integer<0,2> );
// [EN] ai_blockedFailSafe: enable the fail-safe for blocked AI.
// [RU] ai_blockedFailSafe: включить защиту от застревания ИИ.
idCVar ai_blockedFailSafe(			"ai_blockedFailSafe",		"1",			CVAR_GAME | CVAR_BOOL, "enable blocked fail safe handling" );
	
// [EN] g_dvTime: double-vision duration in seconds.
// [RU] g_dvTime: длительность двоения в секундах.
idCVar g_dvTime(					"g_dvTime",					"1",			CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_dvAmplitude: double-vision distortion amplitude.
// [RU] g_dvAmplitude: амплитуда искажения при двоении.
idCVar g_dvAmplitude(				"g_dvAmplitude",			"0.001",		CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_dvFrequency: double-vision distortion frequency.
// [RU] g_dvFrequency: частота искажения при двоении.
idCVar g_dvFrequency(				"g_dvFrequency",			"0.5",			CVAR_GAME | CVAR_FLOAT, "" );

// [EN] g_kickTime: view-kick duration in seconds.
// [RU] g_kickTime: длительность «пинка» камеры в секундах.
idCVar g_kickTime(					"g_kickTime",				"1",			CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_kickAmplitude: view-kick amplitude.
// [RU] g_kickAmplitude: амплитуда «пинка» камеры.
idCVar g_kickAmplitude(				"g_kickAmplitude",			"0.0001",		CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_blobTime: blob effect duration in seconds.
// [RU] g_blobTime: длительность эффекта «пятна» в секундах.
idCVar g_blobTime(					"g_blobTime",				"1",			CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_blobSize: blob effect size.
// [RU] g_blobSize: размер эффекта «пятна».
idCVar g_blobSize(					"g_blobSize",				"1",			CVAR_GAME | CVAR_FLOAT, "" );

// [EN] g_testHealthVision: test the health-dependent vision effect.
// [RU] g_testHealthVision: тестировать эффект зрения, зависящий от здоровья.
idCVar g_testHealthVision(			"g_testHealthVision",		"0",			CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_editEntityMode: what can be dragged in edit mode (0 off, 1 lights, 2 sounds, 3 AF, 4 particles, 5 monsters, 6 names, 7 models).
// [RU] g_editEntityMode: что можно перетаскивать в режиме редактирования (0 выкл, 1 свет, 2 звуки, 3 AF, 4 частицы, 5 монстры, 6 имена, 7 модели).
idCVar g_editEntityMode(			"g_editEntityMode",			"0",			CVAR_GAME | CVAR_INTEGER,	"0 = off\n"
																											"1 = lights\n"
																											"2 = sounds\n"
																											"3 = articulated figures\n"
																											"4 = particle systems\n"
																											"5 = monsters\n"
																											"6 = entity names\n"
																											"7 = entity models", 0, 7, idCmdSystem::ArgCompletion_Integer<0,7> );
// [EN] g_dragEntity: drag physics objects by aiming at them and holding fire.
// [RU] g_dragEntity: перетаскивать физические объекты, наведясь на них и удерживая огонь.
idCVar g_dragEntity(				"g_dragEntity",				"0",			CVAR_GAME | CVAR_BOOL, "allows dragging physics objects around by placing the crosshair over them and holding the fire button" );
// [EN] g_dragDamping: damping of dragged objects.
// [RU] g_dragDamping: затухание движения перетаскиваемых объектов.
idCVar g_dragDamping(				"g_dragDamping",			"0.5",			CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_dragShowSelection: highlight the dragged object.
// [RU] g_dragShowSelection: подсвечивать перетаскиваемый объект.
idCVar g_dragShowSelection(			"g_dragShowSelection",		"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] g_dropItemRotation: rotation of dropped items.
// [RU] g_dropItemRotation: поворот выбрасываемых предметов.
idCVar g_dropItemRotation(			"g_dropItemRotation",		"",				CVAR_GAME, "" );

// [EN] g_vehicleVelocity: vehicle velocity scale.
// [RU] g_vehicleVelocity: масштаб скорости транспорта.
idCVar g_vehicleVelocity(			"g_vehicleVelocity",		"1000",			CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_vehicleForce: vehicle force scale.
// [RU] g_vehicleForce: масштаб силы транспорта.
idCVar g_vehicleForce(				"g_vehicleForce",			"50000",		CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_vehicleSuspensionUp: suspension upward travel.
// [RU] g_vehicleSuspensionUp: ход подвески вверх.
idCVar g_vehicleSuspensionUp(		"g_vehicleSuspensionUp",	"32",			CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_vehicleSuspensionDown: suspension downward travel.
// [RU] g_vehicleSuspensionDown: ход подвески вниз.
idCVar g_vehicleSuspensionDown(		"g_vehicleSuspensionDown",	"20",			CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_vehicleSuspensionKCompress: suspension spring compression constant.
// [RU] g_vehicleSuspensionKCompress: коэффициент сжатия пружины подвески.
idCVar g_vehicleSuspensionKCompress("g_vehicleSuspensionKCompress","200",		CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_vehicleSuspensionDamping: suspension damping constant.
// [RU] g_vehicleSuspensionDamping: коэффициент затухания подвески.
idCVar g_vehicleSuspensionDamping(	"g_vehicleSuspensionDamping","400",			CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_vehicleTireFriction: tire friction.
// [RU] g_vehicleTireFriction: трение шин.
idCVar g_vehicleTireFriction(		"g_vehicleTireFriction",	"0.8",			CVAR_GAME | CVAR_FLOAT, "" );

// [EN] ik_enable: enable inverse kinematics.
// [RU] ik_enable: включить инверсную кинематику.
idCVar ik_enable(					"ik_enable",				"1",			CVAR_GAME | CVAR_BOOL, "enable IK" );
// [EN] ik_debug: draw IK debug lines.
// [RU] ik_debug: рисовать отладочные линии IK.
idCVar ik_debug(					"ik_debug",					"0",			CVAR_GAME | CVAR_BOOL, "show IK debug lines" );

// [EN] af_useLinearTime: use the linear-time algorithm for tree-like structures.
// [RU] af_useLinearTime: использовать линейный по времени алгоритм для древовидных структур.
idCVar af_useLinearTime(			"af_useLinearTime",			"1",			CVAR_GAME | CVAR_BOOL, "use linear time algorithm for tree-like structures" );
// [EN] af_useImpulseFriction: use impulse-based contact friction.
// [RU] af_useImpulseFriction: использовать импульсное трение контактов.
idCVar af_useImpulseFriction(		"af_useImpulseFriction",	"0",			CVAR_GAME | CVAR_BOOL, "use impulse based contact friction" );
// [EN] af_useJointImpulseFriction: use impulse-based joint friction.
// [RU] af_useJointImpulseFriction: использовать импульсное трение суставов.
idCVar af_useJointImpulseFriction(	"af_useJointImpulseFriction","0",			CVAR_GAME | CVAR_BOOL, "use impulse based joint friction" );
// [EN] af_useSymmetry: exploit the symmetry of the constraint matrix.
// [RU] af_useSymmetry: использовать симметрию матрицы ограничений.
idCVar af_useSymmetry(				"af_useSymmetry",			"1",			CVAR_GAME | CVAR_BOOL, "use constraint matrix symmetry" );
// [EN] af_skipSelfCollision: skip collisions between bodies of the same figure.
// [RU] af_skipSelfCollision: пропускать столкновения тел одной фигуры.
idCVar af_skipSelfCollision(		"af_skipSelfCollision",		"0",			CVAR_GAME | CVAR_BOOL, "skip self collision detection" );
// [EN] af_skipLimits: ignore joint limits.
// [RU] af_skipLimits: игнорировать ограничения суставов.
idCVar af_skipLimits(				"af_skipLimits",			"0",			CVAR_GAME | CVAR_BOOL, "skip joint limits" );
// [EN] af_skipFriction: disable friction.
// [RU] af_skipFriction: отключить трение.
idCVar af_skipFriction(				"af_skipFriction",			"0",			CVAR_GAME | CVAR_BOOL, "skip friction" );
// [EN] af_forceFriction: force this friction value (-1 = use computed friction).
// [RU] af_forceFriction: навязать это значение трения (-1 = вычислять трение).
idCVar af_forceFriction(			"af_forceFriction",			"-1",			CVAR_GAME | CVAR_FLOAT, "force the given friction value" );
// [EN] af_maxLinearVelocity: maximum linear velocity of bodies.
// [RU] af_maxLinearVelocity: максимальная линейная скорость тел.
idCVar af_maxLinearVelocity(		"af_maxLinearVelocity",		"128",			CVAR_GAME | CVAR_FLOAT, "maximum linear velocity" );
// [EN] af_maxAngularVelocity: maximum angular velocity of bodies.
// [RU] af_maxAngularVelocity: максимальная угловая скорость тел.
idCVar af_maxAngularVelocity(		"af_maxAngularVelocity",	"1.57",			CVAR_GAME | CVAR_FLOAT, "maximum angular velocity" );
// [EN] af_timeScale: time scale of the simulation.
// [RU] af_timeScale: масштаб времени симуляции.
idCVar af_timeScale(				"af_timeScale",				"1",			CVAR_GAME | CVAR_FLOAT, "scales the time" );
// [EN] af_jointFrictionScale: scale applied to joint friction.
// [RU] af_jointFrictionScale: масштаб трения суставов.
idCVar af_jointFrictionScale(		"af_jointFrictionScale",	"0",			CVAR_GAME | CVAR_FLOAT, "scales the joint friction" );
// [EN] af_contactFrictionScale: scale applied to contact friction.
// [RU] af_contactFrictionScale: масштаб трения контактов.
idCVar af_contactFrictionScale(		"af_contactFrictionScale",	"0",			CVAR_GAME | CVAR_FLOAT, "scales the contact friction" );
// [EN] af_highlightBody: name of the body to highlight.
// [RU] af_highlightBody: имя подсвечиваемого тела.
idCVar af_highlightBody(			"af_highlightBody",			"",				CVAR_GAME, "name of the body to highlight" );
// [EN] af_highlightConstraint: name of the constraint to highlight.
// [RU] af_highlightConstraint: имя подсвечиваемого ограничения.
idCVar af_highlightConstraint(		"af_highlightConstraint",	"",				CVAR_GAME, "name of the constraint to highlight" );
// [EN] af_showTimings: show AF CPU usage.
// [RU] af_showTimings: показывать загрузку процессора симуляцией AF.
idCVar af_showTimings(				"af_showTimings",			"0",			CVAR_GAME | CVAR_BOOL, "show articulated figure cpu usage" );
// [EN] af_showConstraints: draw constraints.
// [RU] af_showConstraints: рисовать ограничения.
idCVar af_showConstraints(			"af_showConstraints",		"0",			CVAR_GAME | CVAR_BOOL, "show constraints" );
// [EN] af_showConstraintNames: show constraint names.
// [RU] af_showConstraintNames: показывать имена ограничений.
idCVar af_showConstraintNames(		"af_showConstraintNames",	"0",			CVAR_GAME | CVAR_BOOL, "show constraint names" );
// [EN] af_showConstrainedBodies: show the two bodies of the highlighted constraint.
// [RU] af_showConstrainedBodies: показывать два тела подсвеченного ограничения.
idCVar af_showConstrainedBodies(	"af_showConstrainedBodies",	"0",			CVAR_GAME | CVAR_BOOL, "show the two bodies contrained by the highlighted constraint" );
// [EN] af_showPrimaryOnly: show primary constraints only.
// [RU] af_showPrimaryOnly: показывать только первичные ограничения.
idCVar af_showPrimaryOnly(			"af_showPrimaryOnly",		"0",			CVAR_GAME | CVAR_BOOL, "show primary constraints only" );
// [EN] af_showTrees: show the body trees.
// [RU] af_showTrees: показывать деревья тел.
idCVar af_showTrees(				"af_showTrees",				"0",			CVAR_GAME | CVAR_BOOL, "show tree-like structures" );
// [EN] af_showLimits: show joint limits.
// [RU] af_showLimits: показывать ограничения суставов.
idCVar af_showLimits(				"af_showLimits",			"0",			CVAR_GAME | CVAR_BOOL, "show joint limits" );
// [EN] af_showBodies: show bodies.
// [RU] af_showBodies: показывать тела.
idCVar af_showBodies(				"af_showBodies",			"0",			CVAR_GAME | CVAR_BOOL, "show bodies" );
// [EN] af_showBodyNames: show body names.
// [RU] af_showBodyNames: показывать имена тел.
idCVar af_showBodyNames(			"af_showBodyNames",			"0",			CVAR_GAME | CVAR_BOOL, "show body names" );
// [EN] af_showMass: show the mass of each body.
// [RU] af_showMass: показывать массу каждого тела.
idCVar af_showMass(					"af_showMass",				"0",			CVAR_GAME | CVAR_BOOL, "show the mass of each body" );
// [EN] af_showTotalMass: show the total mass of each figure.
// [RU] af_showTotalMass: показывать суммарную массу каждой фигуры.
idCVar af_showTotalMass(			"af_showTotalMass",			"0",			CVAR_GAME | CVAR_BOOL, "show the total mass of each articulated figure" );
// [EN] af_showInertia: show the inertia tensor of each body.
// [RU] af_showInertia: показывать тензор инерции каждого тела.
idCVar af_showInertia(				"af_showInertia",			"0",			CVAR_GAME | CVAR_BOOL, "show the inertia tensor of each body" );
// [EN] af_showVelocity: show the velocity of each body.
// [RU] af_showVelocity: показывать скорость каждого тела.
idCVar af_showVelocity(				"af_showVelocity",			"0",			CVAR_GAME | CVAR_BOOL, "show the velocity of each body" );
// [EN] af_showActive: show only figures that are not at rest.
// [RU] af_showActive: показывать только фигуры, которые не находятся в покое.
idCVar af_showActive(				"af_showActive",			"0",			CVAR_GAME | CVAR_BOOL, "show tree-like structures of articulated figures not at rest" );
// [EN] af_testSolid: test for bodies initially stuck in solid geometry.
// [RU] af_testSolid: проверять тела, изначально застрявшие в твёрдой геометрии.
idCVar af_testSolid(				"af_testSolid",				"1",			CVAR_GAME | CVAR_BOOL, "test for bodies initially stuck in solid" );

// [EN] rb_showTimings: show rigid-body CPU usage.
// [RU] rb_showTimings: показывать загрузку процессора физикой твёрдых тел.
idCVar rb_showTimings(				"rb_showTimings",			"0",			CVAR_GAME | CVAR_BOOL, "show rigid body cpu usage" );
// [EN] rb_showBodies: draw rigid bodies.
// [RU] rb_showBodies: рисовать твёрдые тела.
idCVar rb_showBodies(				"rb_showBodies",			"0",			CVAR_GAME | CVAR_BOOL, "show rigid bodies" );
// [EN] rb_showMass: show the mass of each rigid body.
// [RU] rb_showMass: показывать массу каждого твёрдого тела.
idCVar rb_showMass(					"rb_showMass",				"0",			CVAR_GAME | CVAR_BOOL, "show the mass of each rigid body" );
// [EN] rb_showInertia: show the inertia tensor of each rigid body.
// [RU] rb_showInertia: показывать тензор инерции каждого твёрдого тела.
idCVar rb_showInertia(				"rb_showInertia",			"0",			CVAR_GAME | CVAR_BOOL, "show the inertia tensor of each rigid body" );
// [EN] rb_showVelocity: show the velocity of each rigid body.
// [RU] rb_showVelocity: показывать скорость каждого твёрдого тела.
idCVar rb_showVelocity(				"rb_showVelocity",			"0",			CVAR_GAME | CVAR_BOOL, "show the velocity of each rigid body" );
// [EN] rb_showActive: show only rigid bodies that are not at rest.
// [RU] rb_showActive: показывать только твёрдые тела, которые не в покое.
idCVar rb_showActive(				"rb_showActive",			"0",			CVAR_GAME | CVAR_BOOL, "show rigid bodies that are not at rest" );

// [EN] Original note: the default values of the pm_* cvars are overridden by def/player.def.
// [RU] Примечание оригинала: значения pm_* по умолчанию переопределяются в def/player.def.
// The default values for player movement cvars are set in def/player.def
// [EN] pm_jumpheight: approximate jump height in game units.
// [RU] pm_jumpheight: примерная высота прыжка в игровых юнитах.
idCVar pm_jumpheight(				"pm_jumpheight",			"48",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "approximate hieght the player can jump" );
// [EN] pm_stepsize: maximum step the player can climb without jumping.
// [RU] pm_stepsize: максимальная ступенька, на которую игрок заходит без прыжка.
idCVar pm_stepsize(					"pm_stepsize",				"16",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "maximum height the player can step up without jumping" );
// [EN] pm_crouchspeed: speed while crouched.
// [RU] pm_crouchspeed: скорость в приседе.
idCVar pm_crouchspeed(				"pm_crouchspeed",			"80",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "speed the player can move while crouched" );
// [EN] pm_walkspeed: walking speed.
// [RU] pm_walkspeed: скорость ходьбы.
idCVar pm_walkspeed(				"pm_walkspeed",				"140",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "speed the player can move while walking" );
// [EN] pm_runspeed: running speed.
// [RU] pm_runspeed: скорость бега.
idCVar pm_runspeed(					"pm_runspeed",				"220",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "speed the player can move while running" );
// [EN] pm_noclipspeed: speed in noclip mode.
// [RU] pm_noclipspeed: скорость в режиме noclip.
idCVar pm_noclipspeed(				"pm_noclipspeed",			"200",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "speed the player can move while in noclip" );
// [EN] pm_spectatespeed: speed while spectating.
// [RU] pm_spectatespeed: скорость в режиме наблюдателя.
idCVar pm_spectatespeed(			"pm_spectatespeed",			"450",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "speed the player can move while spectating" );
// [EN] pm_spectatebbox: size of the spectator bounding box.
// [RU] pm_spectatebbox: размер рамки наблюдателя.
idCVar pm_spectatebbox(				"pm_spectatebbox",			"32",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "size of the spectator bounding box" );
// [EN] pm_usecylinder: use a cylinder instead of a box for player collisions.
// [RU] pm_usecylinder: использовать цилиндр вместо коробки для столкновений игрока.
idCVar pm_usecylinder(				"pm_usecylinder",			"0",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_BOOL, "use a cylinder approximation instead of a bounding box for player collision detection" );
// [EN] pm_minviewpitch: how far the view can look up (negative = up).
// [RU] pm_minviewpitch: насколько взгляд может уйти вверх (отрицательные значения = вверх).
idCVar pm_minviewpitch(				"pm_minviewpitch",			"-89",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "amount player's view can look up (negative values are up)" );
// [EN] pm_maxviewpitch: how far the view can look down.
// [RU] pm_maxviewpitch: насколько взгляд может уйти вниз.
idCVar pm_maxviewpitch(				"pm_maxviewpitch",			"89",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "amount player's view can look down" );
// [EN] pm_stamina: how long the player can run, in seconds.
// [RU] pm_stamina: сколько времени игрок может бежать, в секундах.
idCVar pm_stamina(					"pm_stamina",				"24",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "length of time player can run" );
// [EN] pm_staminathreshold: below this stamina the player slows to a walk.
// [RU] pm_staminathreshold: ниже этой выносливости игрок замедляется до шага.
idCVar pm_staminathreshold(			"pm_staminathreshold",		"45",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "when stamina drops below this value, player gradually slows to a walk" );
// [EN] pm_staminarate: rate at which stamina is regained (pm_stamina / rate = full recharge time).
// [RU] pm_staminarate: скорость восстановления выносливости (pm_stamina / rate = время полного восстановления).
idCVar pm_staminarate(				"pm_staminarate",			"0.75",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "rate that player regains stamina. divide pm_stamina by this value to determine how long it takes to fully recharge." );
// [EN] pm_crouchheight: collision box height while crouched.
// [RU] pm_crouchheight: высота коробки столкновений в приседе.
idCVar pm_crouchheight(				"pm_crouchheight",			"38",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "height of player's bounding box while crouched" );
// [EN] pm_crouchviewheight: view height while crouched.
// [RU] pm_crouchviewheight: высота камеры в приседе.
idCVar pm_crouchviewheight(			"pm_crouchviewheight",		"32",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "height of player's view while crouched" );
// [EN] pm_normalheight: collision box height while standing.
// [RU] pm_normalheight: высота коробки столкновений стоя.
idCVar pm_normalheight(				"pm_normalheight",			"74",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "height of player's bounding box while standing" );
// [EN] pm_normalviewheight: view height while standing.
// [RU] pm_normalviewheight: высота камеры стоя.
idCVar pm_normalviewheight(			"pm_normalviewheight",		"68",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "height of player's view while standing" );
// [EN] pm_deadheight: collision box height when dead.
// [RU] pm_deadheight: высота коробки столкновений мёртвого игрока.
idCVar pm_deadheight(				"pm_deadheight",			"20",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "height of player's bounding box while dead" );
// [EN] pm_deadviewheight: view height when dead.
// [RU] pm_deadviewheight: высота камеры мёртвого игрока.
idCVar pm_deadviewheight(			"pm_deadviewheight",		"10",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "height of player's view while dead" );
// [EN] pm_crouchrate: time it takes to go from standing to crouching.
// [RU] pm_crouchrate: время перехода из стойки в присед.
idCVar pm_crouchrate(				"pm_crouchrate",			"0.87",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "time it takes for player's view to change from standing to crouching" );
// [EN] pm_bboxwidth: x/y size of the player's bounding box.
// [RU] pm_bboxwidth: размер рамки игрока по x/y.
idCVar pm_bboxwidth(				"pm_bboxwidth",				"32",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "x/y size of player's bounding box" );
// [EN] pm_crouchbob: view bob while crouch-walking.
// [RU] pm_crouchbob: покачивание камеры при ходьбе в приседе.
idCVar pm_crouchbob(				"pm_crouchbob",				"0.5",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "bob much faster when crouched" );
// [EN] pm_walkbob: view bob while walking.
// [RU] pm_walkbob: покачивание камеры при ходьбе.
idCVar pm_walkbob(					"pm_walkbob",				"0.3",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "bob slowly when walking" );
// [EN] pm_runbob: view bob while running.
// [RU] pm_runbob: покачивание камеры при беге.
idCVar pm_runbob(					"pm_runbob",				"0.4",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "bob faster when running" );
// [EN] pm_runpitch: pitch component of the running bob.
// [RU] pm_runpitch: наклон камеры при беге.
idCVar pm_runpitch(					"pm_runpitch",				"0.002",		CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "" );
// [EN] pm_runroll: roll component of the running bob.
// [RU] pm_runroll: крен камеры при беге.
idCVar pm_runroll(					"pm_runroll",				"0.005",		CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "" );
// [EN] pm_bobup: vertical bob offset.
// [RU] pm_bobup: вертикальный сдвиг покачивания.
idCVar pm_bobup(					"pm_bobup",					"0.005",		CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "" );
// [EN] pm_bobpitch: pitch component of the generic bob.
// [RU] pm_bobpitch: наклон общего покачивания.
idCVar pm_bobpitch(					"pm_bobpitch",				"0.002",		CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "" );
// [EN] pm_bobroll: roll component of the generic bob.
// [RU] pm_bobroll: крен общего покачивания.
idCVar pm_bobroll(					"pm_bobroll",				"0.002",		CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "" );
// [EN] pm_thirdPersonRange: camera distance in third person.
// [RU] pm_thirdPersonRange: расстояние камеры в третьем лице.
idCVar pm_thirdPersonRange(			"pm_thirdPersonRange",		"80",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "camera distance from player in 3rd person" );
// [EN] pm_thirdPersonHeight: camera height in third person.
// [RU] pm_thirdPersonHeight: высота камеры в третьем лице.
idCVar pm_thirdPersonHeight(		"pm_thirdPersonHeight",		"0",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "height of camera from normal view height in 3rd person" );
// [EN] pm_thirdPersonAngle: camera direction in degrees (0 = behind, 180 = in front).
// [RU] pm_thirdPersonAngle: направление камеры в градусах (0 = сзади, 180 = спереди).
idCVar pm_thirdPersonAngle(			"pm_thirdPersonAngle",		"0",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_FLOAT, "direction of camera from player in 3rd person in degrees (0 = behind player, 180 = in front)" );
// [EN] pm_thirdPersonClip: clip the third-person camera against the world.
// [RU] pm_thirdPersonClip: обрезать камеру третьего лица о мир.
idCVar pm_thirdPersonClip(			"pm_thirdPersonClip",		"1",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_BOOL, "clip third person view into world space" );
// [EN] pm_thirdPerson: enable third-person view.
// [RU] pm_thirdPerson: включить вид от третьего лица.
idCVar pm_thirdPerson(				"pm_thirdPerson",			"0",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_BOOL, "enables third person view" );
// [EN] pm_thirdPersonDeath: third-person view when the player dies.
// [RU] pm_thirdPersonDeath: вид от третьего лица при смерти игрока.
idCVar pm_thirdPersonDeath(			"pm_thirdPersonDeath",		"0",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_BOOL, "enables third person view when player dies" );
// [EN] pm_modelView: draw from the player model POV (1 = always, 2 = when dead).
// [RU] pm_modelView: рисовать от лица модели игрока (1 = всегда, 2 = при смерти).
idCVar pm_modelView(				"pm_modelView",				"0",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_INTEGER, "draws camera from POV of player model (1 = always, 2 = when dead)", 0, 2, idCmdSystem::ArgCompletion_Integer<0,2> );
// [EN] pm_airTics: milliseconds without air before the player starts drowning.
// [RU] pm_airTics: миллисекунды без воздуха до начала утопления.
idCVar pm_airTics(					"pm_air",					"1800",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_INTEGER, "how long in milliseconds the player can go without air before he starts taking damage" );

// [EN] g_showPlayerShadow: draw the player's shadow.
// [RU] g_showPlayerShadow: рисовать тень игрока.
idCVar g_showPlayerShadow(			"g_showPlayerShadow",		"0",			CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL, "enables shadow of player model" );
// [EN] g_showHud: show the HUD.
// [RU] g_showHud: показывать HUD.
idCVar g_showHud(					"g_showHud",				"1",			CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL, "" );
// [EN] g_showProjectilePct: display the player's hit percentage.
// [RU] g_showProjectilePct: показывать процент попаданий игрока.
idCVar g_showProjectilePct(			"g_showProjectilePct",		"0",			CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL, "enables display of player hit percentage" );
// [EN] g_showBrass: eject shell casings from weapons.
// [RU] g_showBrass: выбрасывать гильзы из оружия.
idCVar g_showBrass(					"g_showBrass",				"1",			CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL, "enables ejected shells from weapon" );
// [EN] g_gun_x: X offset of the first-person weapon.
// [RU] g_gun_x: смещение оружия от первого лица по X.
idCVar g_gun_x(						"g_gunX",					"0",			CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_gun_y: Y offset of the first-person weapon.
// [RU] g_gun_y: смещение оружия от первого лица по Y.
idCVar g_gun_y(						"g_gunY",					"0",			CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_gun_z: Z offset of the first-person weapon.
// [RU] g_gun_z: смещение оружия от первого лица по Z.
idCVar g_gun_z(						"g_gunZ",					"0",			CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_viewNodalX: X position of the camera pivot.
// [RU] g_viewNodalX: положение точки вращения камеры по X.
idCVar g_viewNodalX(				"g_viewNodalX",				"0",			CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_viewNodalZ: Z position of the camera pivot.
// [RU] g_viewNodalZ: положение точки вращения камеры по Z.
idCVar g_viewNodalZ(				"g_viewNodalZ",				"0",			CVAR_GAME | CVAR_FLOAT, "" );
// [EN] g_fov: field of view in degrees.
// [RU] g_fov: угол обзора в градусах.
idCVar g_fov(						"g_fov",					"90",			CVAR_GAME | CVAR_INTEGER | CVAR_NOCHEAT, "" );
// [EN] g_skipViewEffects: skip damage and other view effects.
// [RU] g_skipViewEffects: пропускать эффекты урона и прочие экранные эффекты.
idCVar g_skipViewEffects(			"g_skipViewEffects",		"0",			CVAR_GAME | CVAR_BOOL, "skip damage and other view effects" );
// [EN] g_mpWeaponAngleScale: weapon sway control in multiplayer.
// [RU] g_mpWeaponAngleScale: управление покачиванием оружия в сетевой игре.
idCVar g_mpWeaponAngleScale(		"g_mpWeaponAngleScale",		"0",			CVAR_GAME | CVAR_FLOAT, "Control the weapon sway in MP" );

// [EN] g_testParticle: particle type being tested by the particle editor.
// [RU] g_testParticle: тип частиц, тестируемый редактором частиц.
idCVar g_testParticle(				"g_testParticle",			"0",			CVAR_GAME | CVAR_INTEGER, "test particle visualation, set by the particle editor" );
// [EN] g_testParticleName: name of the particle system being tested.
// [RU] g_testParticleName: имя тестируемой системы частиц.
idCVar g_testParticleName(			"g_testParticleName",		"",				CVAR_GAME, "name of the particle being tested by the particle editor" );
// [EN] g_testModelRotate: test model rotation speed.
// [RU] g_testModelRotate: скорость вращения тестовой модели.
idCVar g_testModelRotate(			"g_testModelRotate",		"0",			CVAR_GAME, "test model rotation speed" );
// [EN] g_testPostProcess: material drawn over the screen for testing.
// [RU] g_testPostProcess: материал, рисуемый поверх экрана для теста.
idCVar g_testPostProcess(			"g_testPostProcess",		"",				CVAR_GAME, "name of material to draw over screen" );
// [EN] g_testModelAnimate: test model animation mode (0 cycle+reset origin, 1 cycle fixed origin, 2 cycle continuous origin, 3 frame by frame, 4 play once).
// [RU] g_testModelAnimate: режим анимации тестовой модели (0 цикл со сбросом начала, 1 цикл с фиксированным началом, 2 цикл с непрерывным началом, 3 покадрово, 4 один раз).
idCVar g_testModelAnimate(			"g_testModelAnimate",		"0",			CVAR_GAME | CVAR_INTEGER, "test model animation,\n"
																							"0 = cycle anim with origin reset\n"
																							"1 = cycle anim with fixed origin\n"
																							"2 = cycle anim with continuous origin\n"
																							"3 = frame by frame with continuous origin\n"
																							"4 = play anim once", 0, 4, idCmdSystem::ArgCompletion_Integer<0,4> );
// [EN] g_testModelBlend: number of frames to blend between animations.
// [RU] g_testModelBlend: число кадров смешивания между анимациями.
idCVar g_testModelBlend(			"g_testModelBlend",			"0",			CVAR_GAME | CVAR_INTEGER, "number of frames to blend" );
// [EN] g_testDeath: test death animations.
// [RU] g_testDeath: тестировать анимации смерти.
idCVar g_testDeath(					"g_testDeath",				"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] g_exportMask: mask used when exporting models.
// [RU] g_exportMask: маска при экспорте моделей.
idCVar g_exportMask(				"g_exportMask",				"",				CVAR_GAME, "" );
// [EN] g_flushSave: 1 = do not buffer save-game file writing.
// [RU] g_flushSave: 1 = не буферизовать запись файлов сохранений.
idCVar g_flushSave(					"g_flushSave",				"0",			CVAR_GAME | CVAR_BOOL, "1 = don't buffer file writing for save games." );

// [EN] aas_test: run AAS tests.
// [RU] aas_test: запускать тесты AAS.
idCVar aas_test(					"aas_test",					"0",			CVAR_GAME | CVAR_INTEGER, "" );
// [EN] aas_showAreas: draw AAS areas.
// [RU] aas_showAreas: рисовать области AAS.
idCVar aas_showAreas(				"aas_showAreas",			"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] aas_showPath: draw the AAS path.
// [RU] aas_showPath: рисовать путь AAS.
idCVar aas_showPath(				"aas_showPath",				"0",			CVAR_GAME | CVAR_INTEGER, "" );
// [EN] aas_showFlyPath: draw the flying AAS path.
// [RU] aas_showFlyPath: рисовать «летающий» путь AAS.
idCVar aas_showFlyPath(				"aas_showFlyPath",			"0",			CVAR_GAME | CVAR_INTEGER, "" );
// [EN] aas_showWallEdges: draw AAS wall edges.
// [RU] aas_showWallEdges: рисовать рёбра стен AAS.
idCVar aas_showWallEdges(			"aas_showWallEdges",		"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] aas_showHideArea: draw hiding areas.
// [RU] aas_showHideArea: рисовать области укрытия.
idCVar aas_showHideArea(			"aas_showHideArea",			"0",			CVAR_GAME | CVAR_INTEGER, "" );
// [EN] aas_pullPlayer: pull the player to an AAS area.
// [RU] aas_pullPlayer: притягивать игрока к области AAS.
idCVar aas_pullPlayer(				"aas_pullPlayer",			"0",			CVAR_GAME | CVAR_INTEGER, "" );
// [EN] aas_randomPullPlayer: pull the player to a random AAS area.
// [RU] aas_randomPullPlayer: притягивать игрока к случайной области AAS.
idCVar aas_randomPullPlayer(		"aas_randomPullPlayer",		"0",			CVAR_GAME | CVAR_BOOL, "" );
// [EN] aas_goalArea: goal area for AAS path tests.
// [RU] aas_goalArea: целевая область для тестов путей AAS.
idCVar aas_goalArea(				"aas_goalArea",				"0",			CVAR_GAME | CVAR_INTEGER, "" );
// [EN] aas_showPushIntoArea: draw the push into area direction.
// [RU] aas_showPushIntoArea: рисовать направление выталкивания в область.
idCVar aas_showPushIntoArea(		"aas_showPushIntoArea",		"0",			CVAR_GAME | CVAR_BOOL, "" );

// [EN] g_password: password clients need to join the game.
// [RU] g_password: пароль, нужный клиентам для входа в игру.
idCVar g_password(					"g_password",				"",				CVAR_GAME | CVAR_ARCHIVE, "game password" );
// [EN] password: client-side password used when connecting.
// [RU] password: пароль клиента при подключении.
idCVar password(					"password",					"",				CVAR_GAME | CVAR_NOCHEAT, "client password used when connecting" );

// [EN] g_countDown: pre-game countdown in seconds (4..3600).
// [RU] g_countDown: обратный отсчёт перед игрой в секундах (4..3600).
idCVar g_countDown(					"g_countDown",				"10",			CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE, "pregame countdown in seconds", 4, 3600 );
// [EN] g_gameReviewPause: score review time at the end of a match, in seconds.
// [RU] g_gameReviewPause: время просмотра счёта в конце матча в секундах.
idCVar g_gameReviewPause(			"g_gameReviewPause",		"10",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_INTEGER | CVAR_ARCHIVE, "scores review time in seconds (at end game)", 2, 3600 );
// [EN] g_TDMArrows: draw arrows over teammates in team deathmatch.
// [RU] g_TDMArrows: рисовать стрелки над союзниками в командном deathmatch.
idCVar g_TDMArrows(					"g_TDMArrows",				"1",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_BOOL, "draw arrows over teammates in team deathmatch" );
// [EN] g_balanceTDM: keep teams even in team deathmatch.
// [RU] g_balanceTDM: поддерживать равенство команд в командном deathmatch.
idCVar g_balanceTDM(				"g_balanceTDM",				"1",			CVAR_GAME | CVAR_BOOL, "maintain even teams" );

// [EN] net_clientPredictGUI: test GUIs in networking without prediction.
// [RU] net_clientPredictGUI: тестировать GUI в сети без предсказания.
idCVar net_clientPredictGUI(		"net_clientPredictGUI",		"1",			CVAR_GAME | CVAR_BOOL, "test guis in networking without prediction" );

// [EN] g_voteFlags: bit mask of votes NOT allowed on this server (1 restart, 2 time limit, 4 frag limit, 8 game type, 16 kick, 32 change map, 64 spectators, 128 next map).
// [RU] g_voteFlags: битовая маска голосований, ЗАПРЕЩЁННЫХ на сервере (1 рестарт, 2 лимит времени, 4 лимит фрагов, 8 тип игры, 16 кик, 32 смена карты, 64 наблюдатели, 128 следующая карта).
idCVar g_voteFlags(					"g_voteFlags",				"0",			CVAR_GAME | CVAR_NETWORKSYNC | CVAR_INTEGER | CVAR_ARCHIVE, "vote flags. bit mask of votes not allowed on this server\n"
																					"bit 0 (+1)   restart now\n"
																					"bit 1 (+2)   time limit\n"
																					"bit 2 (+4)   frag limit\n"
																					"bit 3 (+8)   game type\n"
																					"bit 4 (+16)  kick player\n"
																					"bit 5 (+32)  change map\n"
																					"bit 6 (+64)  spectators\n"
																					"bit 7 (+128) next map" );
// [EN] g_mapCycle: map cycling script for multiplayer (see mapcycle.scriptcfg).
// [RU] g_mapCycle: скрипт смены карт для сетевой игры (см. mapcycle.scriptcfg).
idCVar g_mapCycle(					"g_mapCycle",				"mapcycle",		CVAR_GAME | CVAR_ARCHIVE, "map cycling script for multiplayer games - see mapcycle.scriptcfg" );

// [EN] mod_validSkins: semicolon-separated list of skins allowed in this mod.
// [RU] mod_validSkins: список разрешённых в моде скинов через точку с запятой.
idCVar mod_validSkins(				"mod_validSkins",			"skins/characters/player/marine_mp;skins/characters/player/marine_mp_green;skins/characters/player/marine_mp_blue;skins/characters/player/marine_mp_red;skins/characters/player/marine_mp_yellow",		CVAR_GAME | CVAR_ARCHIVE, "valid skins for the game" );

// [EN] net_serverDownload: download redirect mode (0 off, 1 redirect to si_serverURL, 2 builtin download).
// [RU] net_serverDownload: режим перенаправления загрузок (0 выкл, 1 перенаправление на si_serverURL, 2 встроенная загрузка).
idCVar net_serverDownload(			"net_serverDownload",		"0",			CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE, "enable server download redirects. 0: off 1: redirect to si_serverURL 2: use builtin download. see net_serverDl cvars for configuration" );
// [EN] net_serverDlBaseURL: base URL for download redirection.
// [RU] net_serverDlBaseURL: базовый URL перенаправления загрузок.
idCVar net_serverDlBaseURL(			"net_serverDlBaseURL",		"",				CVAR_GAME | CVAR_ARCHIVE, "base URL for the download redirection" );
// [EN] net_serverDlTable: pak names offered for download, separated by semicolons.
// [RU] net_serverDlTable: имена pak-файлов, доступных для загрузки, через точку с запятой.
idCVar net_serverDlTable(			"net_serverDlTable",		"",				CVAR_GAME | CVAR_ARCHIVE, "pak names for which download is provided, seperated by ;" );
