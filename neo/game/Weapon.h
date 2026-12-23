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
[EN] File overview (Weapon.h): idWeapon — the player's weapon entity. It owns
     the weapon definition (projectile/melee/brass/icon), view/world models,
     muzzle flash and lights, ammo and clip state, reload/raise/lower/attack
     states, animated weapon states, script-controlled firing events and GUI
     updates. Changes here directly affect shooting, ammo, damage, recoil,
     visual effects and HUD of the player's arsenal.
[RU] Обзор файла (Weapon.h): idWeapon — сущность оружия игрока. Владеет
     описанием оружия (снаряд/ближний бой/гильза/иконка), моделями от первого лица
     и в мире, вспышкой/светом дула, патронами и магазином, состояниями перезарядки/
     подъёма/опускания/атаки, анимациями, скриптовыми событиями выстрела и GUI.
     Изменения здесь напрямую влияют на стрельбу, патроны, урон, отдачу, эффекты и HUD.
=============================================================================
*/
#ifndef __GAME_WEAPON_H__
#define __GAME_WEAPON_H__

/*
===============================================================================

	Player Weapon

===============================================================================
*/

/* [EN] Weapon status values: WP_READY (can fire), WP_OUTOFAMMO (no ammo), WP_RELOAD (reloading), WP_HOLSTERED (put away), WP_RISING (being raised), WP_LOWERING (being lowered). Controls player input/animation/elevation logic. [RU] Статусы оружия: WP_READY (можно стрелять), WP_OUTOFAMMO (нет патронов), WP_RELOAD (перезарядка), WP_HOLSTERED (убрано), WP_RISING (поднимается), WP_LOWERING (опускается). Управляют вводом/анимацией/логикой подъёма оружия. */
typedef enum {
	WP_READY,
	WP_OUTOFAMMO,
	WP_RELOAD,
	WP_HOLSTERED,
	WP_RISING,
	WP_LOWERING
} weaponStatus_t;

// [EN] Numeric ammo type identifier (index into ammo names/counters). / [RU] Числовой идентификатор типа патронов (индекс в именах/счётчиках патронов).
typedef int ammo_t;
// [EN] Number of ammo types supported (16); bounds ammo arrays/names. / [RU] Число поддерживаемых типов патронов (16); ограничивает массивы/имена патронов.
static const int AMMO_NUMTYPES = 16;

// [EN] Forward declaration: idPlayer is the weapon's owner (player using it). / [RU] Предварительное объявление: idPlayer — владелец оружия (игрок).
class idPlayer;

// [EN] Light ID base for the world-model muzzle flash (used by render lights/targets). / [RU] ID света вспышки дула для мировой модели.
static const int LIGHTID_WORLD_MUZZLE_FLASH = 1;
// [EN] Light ID base for the first-person view muzzle flash. / [RU] ID света вспышки дула для вида от первого лица.
static const int LIGHTID_VIEW_MUZZLE_FLASH = 100;

// [EN] Forward declaration: idMoveableItem is a pickable item type referenced by weapon/GUI helpers. / [RU] Предварительное объявление: idMoveableItem — тип подбираемого предмета, используемый помощниками оружия/GUI.
class idMoveableItem;

/*
====================
idWeapon
[EN] Player weapon entity: handles firing/reloading/raising/lowering animations,
     projectiles/melee/brass, muzzle light/flash, recoil/kick, ammo/clip, script
     events, world/view models and HUD icon. Its state machine and fields define
     how every player gun behaves in combat and what the player sees/hears.
[RU] Сущность оружия игрока: отвечает за анимации стрельбы/перезарядки/подъёма/
     опускания, снаряды/ближний бой/гильзы, свет/вспышку дула, отдачу, патроны/
     магазин, скриптовые события, мировую/видовую модели и иконку HUD. Автомат и поля
     определяют поведение каждого оружия игрока в бою и его вид/звук.
====================
*/
class idWeapon : public idAnimatedEntity {
public:
	// [EN] Registers idWeapon in class/reflection system for spawning and script access. / [RU] Регистрирует idWeapon в системе классов/рефлексии для спавна и доступа из скриптов.
	CLASS_PROTOTYPE( idWeapon );

	// [EN] Constructor: initializes default weapon state/fields before Spawn/GetWeaponDef. / [RU] Конструктор: инициализирует исходное состояние/поля оружия до Spawn/GetWeaponDef.
							idWeapon();
	// [EN] Destructor: releases weapon threads/scripts, lights and owned references on removal. / [RU] Деструктор: освобождает потоки/скрипты оружия, свет и ссылки при удалении.
	virtual					~idWeapon();

	// Init
	// [EN] Spawn: sets up the weapon entity from spawnArgs/owner, initializes script object, world/view models, joints and defaults. / [RU] Spawn: настраивает сущность оружия по spawnArgs/владельцу, инициализирует скрипт, модели мира/вида, суставы и значения по умолчанию.
	void					Spawn( void );
	/* [EN] SetOwner: binds this weapon to a player owner and sets up ownership/model/ammo links; allows the player to use/hold the gun. [RU] SetOwner: привязывает оружие к игроку-владельцу и настраивает связи владения/модели/патронов; игрок может держать и использовать оружие. @param owner [EN] Player owning the weapon / [RU] Игрок-владелец */
	void					SetOwner( idPlayer *owner );
	// [EN] GetOwner: returns the owning idPlayer pointer (or NULL); used by weapons/GUI/scripts. / [RU] GetOwner: возвращает указатель игрока-владельца (или NULL); используется оружием/GUI/скриптами. / @return [EN] Owner player pointer / [RU] Указатель игрока-владельца
	idPlayer*				GetOwner( void );
	// [EN] ShouldConstructScriptObjectAtSpawn: returns whether weapon should create its script object during Spawn (controls weapon scripts running). / [RU] ShouldConstructScriptObjectAtSpawn: сообщает, создавать ли скриптовый объект оружия при Spawn (запуск скриптов оружия). / @return [EN] True if constructed at spawn / [RU] true если создаётся при спавне
	virtual bool			ShouldConstructScriptObjectAtSpawn( void ) const;

	/* [EN] CacheWeapon: static precache helper loading weapon definition/models/sounds/materials so first use in game does not hitch. [RU] CacheWeapon: статический помощник предзагрузки описания/моделей/звуков/материалов оружия, чтобы первое использование не давало рывка. @param weaponName [EN] Weapon entityDef/object name / [RU] Имя описания оружия */
	static void				CacheWeapon( const char *weaponName );

	// save games
	// [EN] Save: archives weapon status, script flags/state, ammo/clip, owner, models, joint/effect timers and hide/berserk data into savegame. / [RU] Save: сохраняет статус оружия, скриптовые флаги/состояние, патроны/магазин, владельца, модели, таймеры эффектов и скрытие/берсерк в сохранение. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Save( idSaveGame *savefile ) const;					// archives object for save game file
	// [EN] Restore: restores weapon state/models/owner/ammo from a savegame so the player keeps the same gun state. / [RU] Restore: восстанавливает состояние/модели/владельца/патроны оружия из сохранения. / @param savefile [EN] Save file / [RU] Файл сохранения
	void					Restore( idRestoreGame *savefile );					// unarchives object from save game file

	// Weapon definition management
	// [EN] Clear: resets weapon definition pointers/dictionaries and state; called when unloading/clearing a weapon or owner. / [RU] Clear: сбрасывает указатели/словари описания оружия и состояние; при выгрузке/очистке оружия или владельца.
	void					Clear( void );
	/* [EN] GetWeaponDef: loads weapon entityDef by objectname and initializes ammo/clip/projectile/melee/GUI properties from definitions. [RU] GetWeaponDef: загружает entityDef оружия по objectname и инициализирует патроны/магазин/снаряд/ближний бой/GUI из описаний. @param objectname [EN] Weapon definition name / [RU] Имя описания оружия @param ammoinclip [EN] Initial ammo in clip / [RU] Начальные патроны в магазине */
	void					GetWeaponDef( const char *objectname, int ammoinclip );
	// [EN] IsLinked: inline, true if weapon entity is linked into the world/model system (ready for use). / [RU] IsLinked: inline, true если оружие связано с миром/системой моделей (готово к использованию). / @return [EN] True if linked / [RU] true если связано
	bool					IsLinked( void );
	// [EN] IsWorldModelReady: inline, true if the world model entity has been created/attached; needed for world pickup/third-person model. / [RU] IsWorldModelReady: inline, true если мировая модель создана/привязана; нужна для вида в мире/от третьего лица. / @return [EN] True if world model exists / [RU] true если мировая модель есть
	bool					IsWorldModelReady( void );

	// GUIs
	// [EN] Icon: returns weapon HUD icon material/name string; shown in player's weapon selection/HUD. / [RU] Icon: возвращает строку/материал иконки оружия для HUD; показывается в выборе оружия/интерфейсе. / @return [EN] Icon name / [RU] Имя иконки
	const char *			Icon( void ) const;
	// [EN] UpdateGUI: refreshes HUD weapon state (ammo, icon, name, selection) through owner GUI; affects what HUD shows. / [RU] UpdateGUI: обновляет состояние оружия в HUD (патроны, иконка, имя, выбор) через GUI владельца; влияет на вид HUD.
	void					UpdateGUI( void );

	/* [EN] SetModel: sets the weapon model (view/world) by name and initializes model joints/animations; changes visible weapon mesh. [RU] SetModel: задаёт модель оружия (вид/мир) по имени и инициализирует суставы/анимации; меняет видимый меш. @param modelname [EN] Model path/name / [RU] Путь/имя модели */
	virtual void			SetModel( const char *modelname );
	/* [EN] GetGlobalJointTransform: computes world/view-space transform of a weapon joint (muzzle, flash, eject, etc.); used to spawn projectiles/brass/flash at the right point. [RU] GetGlobalJointTransform: вычисляет трансформацию сустава оружия (дуло, вспышка, гильза и т.п.) в мире/виде; для спавна снарядов/гильз/вспышки в нужной точке. @param viewModel [EN] True for view model, false for world model / [RU] true для видовой модели, false для мировой @param jointHandle [EN] Joint handle / [RU] Хэндл сустава @param offset [EN] Output position / [RU] Выходная позиция @param axis [EN] Output orientation / [RU] Выходная ориентация @return [EN] True if joint valid / [RU] true если сустав найден */
	bool					GetGlobalJointTransform( bool viewModel, const jointHandle_t jointHandle, idVec3 &offset, idMat3 &axis );
	/* [EN] SetPushVelocity: stores the owner's extra velocity so launched projectiles inherit player movement (e.g. running momentum); affects shot trajectory. [RU] SetPushVelocity: сохраняет дополнительную скорость владельца, чтобы снаряды наследовали движение игрока (бег/прыжок); влияет на траекторию выстрела. @param pushVelocity [EN] Extra velocity vector / [RU] Вектор доп. скорости */
	void					SetPushVelocity( const idVec3 &pushVelocity );
	// [EN] UpdateSkin: applies the configured skin/material to weapon models and returns true if changed; changes weapon appearance/skin. / [RU] UpdateSkin: применяет заданный скин/материал к моделям оружия и возвращает true при изменении; меняет вид/скин оружия. / @return [EN] True if skin changed / [RU] true если скин изменён
	bool					UpdateSkin( void );

	// State control/player interface
	// [EN] Think: per-frame weapon update: script state/animation, muzzle flash/light, kick/recoil, hide-for-GUI, firing/attack timers; core runtime of weapon. / [RU] Think: покадровое обновление оружия: скриптовое состояние/анимация, вспышка/свет дула, отдача, скрытие для GUI, таймеры стрельбы/атаки; ядро работы оружия.
	void					Think( void );
	// [EN] Raise: starts raising the weapon from lowered position (status/anim transitions); player can fire after raise completes. / [RU] Raise: запускает подъём оружия из опущенного положения (статус/анимация); игрок может стрелять после завершения подъёма.
	void					Raise( void );
	// [EN] PutAway: starts lowering/holstering weapon; makes gun unavailable until raised again. / [RU] PutAway: запускает опускание/убирание оружия; оружие недоступно до следующего подъёма.
	void					PutAway( void );
	// [EN] Reload: starts reload animation/process (if not full clip); affected by clip size, ammo availability and script state. / [RU] Reload: запускает анимацию/процесс перезарядки (если магазин не полон); зависит от размера магазина, патронов и скрипта.
	void					Reload( void );
	// [EN] LowerWeapon: script/player request to lower weapon; blocks firing during lowering. / [RU] LowerWeapon: запрос скрипта/игрока опустить оружие; блокирует стрельбу во время опускания.
	void					LowerWeapon( void );
	// [EN] RaiseWeapon: script/player request to raise weapon back to ready; allows firing after rising. / [RU] RaiseWeapon: запрос поднять оружие обратно в готовность; разрешает стрельбу после подъёма.
	void					RaiseWeapon( void );
	// [EN] HideWeapon: hides first-person view weapon (e.g. for cutscene/GUI); affects what player sees in hands. / [RU] HideWeapon: скрывает оружие от первого лица (катсцена/GUI); влияет на вид в руках игрока.
	void					HideWeapon( void );
	// [EN] ShowWeapon: shows first-person view weapon again after HideWeapon. / [RU] ShowWeapon: снова показывает оружие от первого лица после HideWeapon.
	void					ShowWeapon( void );
	// [EN] HideWorldModel: hides the weapon's third-person/world model (e.g. when NPC/world model shouldn't show); visual only. / [RU] HideWorldModel: скрывает мировую модель оружия (вид от третьего лица/в мире); только визуально.
	void					HideWorldModel( void );
	// [EN] ShowWorldModel: shows the world model again after HideWorldModel. / [RU] ShowWorldModel: снова показывает мировую модель после HideWorldModel.
	void					ShowWorldModel( void );
	// [EN] OwnerDied: handles owner death: lowers/drops or hides weapon, stops firing/scripts; affects weapon drop/cleanup. / [RU] OwnerDied: обрабатывает смерть владельца: опускает/бросает или скрывает оружие, останавливает стрельбу/скрипты; влияет на выпадение/очистку.
	void					OwnerDied( void );
	// [EN] BeginAttack: starts attack/firing sequence (script event/aim/fire state); begins damage output until EndAttack. / [RU] BeginAttack: запускает последовательность атаки/стрельбы (скрипт/прицел/огонь); начинает наносить урон до EndAttack.
	void					BeginAttack( void );
	// [EN] EndAttack: ends attack/firing sequence, stops fire state; used for automatic/semi-auto weapons. / [RU] EndAttack: завершает последовательность атаки/стрельбы, останавливает огонь; для автоматического/одиночного оружия.
	void					EndAttack( void );
	// [EN] IsReady: true when weapon status is WP_READY (can fire/reload); player input uses it. / [RU] IsReady: true если статус WP_READY (можно стрелять/перезаряжать); используется вводом игрока. / @return [EN] True if ready / [RU] true если готово
	bool					IsReady( void ) const;
	// [EN] IsReloading: true when weapon is in reload state/status; blocks firing and drives reload UI/anim. / [RU] IsReloading: true если оружие перезаряжается; блокирует стрельбу и ведёт анимацию/UI перезарядки. / @return [EN] True if reloading / [RU] true если перезарядка
	bool					IsReloading( void ) const;
	// [EN] IsHolstered: true when weapon is put away/holstered; player cannot fire it. / [RU] IsHolstered: true если оружие убрано; игрок не может из него стрелять. / @return [EN] True if holstered / [RU] true если убрано
	bool					IsHolstered( void ) const;
	// [EN] ShowCrosshair: returns whether weapon should draw crosshair (e.g. not for melee/flashlight); affects HUD aiming reticle. / [RU] ShowCrosshair: сообщает, нужно ли рисовать прицел оружия (например, не для ближнего боя/фонарика); влияет на прицел HUD. / @return [EN] True if crosshair shown / [RU] true если прицел показывать
	bool					ShowCrosshair( void ) const;
	/* [EN] DropItem: spawns the weapon as a pickup item in the world with given velocity/activate/remove delays and whether owner died; lets dead owner drop weapon for pickup. [RU] DropItem: создаёт оружие как подбираемый предмет в мире с заданной скоростью/задержками активации/удаления и флагом смерти владельца; выпадение оружия для подбора. @param velocity [EN] Initial drop velocity / [RU] Начальная скорость @param activateDelay [EN] Delay before pickup works / [RU] Задержка активации @param removeDelay [EN] Delay before removal / [RU] Задержка удаления @param died [EN] True if owner died / [RU] true если владелец умер @return [EN] Spawned pickup entity / [RU] Созданная сущность-предмет */
	idEntity *				DropItem( const idVec3 &velocity, int activateDelay, int removeDelay, bool died );
	// [EN] CanDrop: returns whether weapon is allowed to drop (allowDrop/spawn settings); controls weapon dropping on death/swap. / [RU] CanDrop: сообщает, разрешено ли выпадение оружия (allowDrop/настройки); управляет выпадением при смерти/смене. / @return [EN] True if can drop / [RU] true если можно выбросить
	bool					CanDrop( void ) const;
	// [EN] WeaponStolen: handles weapon being taken/stolen from owner (e.g. script/event); clears/detaches owner state. / [RU] WeaponStolen: обрабатывает изъятие/кражу оружия у владельца; очищает/отвязывает состояние владельца.
	void					WeaponStolen( void );

	// Script state management
	// [EN] ConstructScriptObject: creates the weapon's script object/thread (weapon state machine) during spawn; lets weapon scripts run. / [RU] ConstructScriptObject: создаёт скриптовый объект/поток оружия (автомат состояний) при спавне; запускает скрипты оружия. / @return [EN] Script thread / [RU] Поток скрипта
	virtual idThread *		ConstructScriptObject( void );
	// [EN] DeconstructScriptObject: destroys/stops the weapon's script object/thread when weapon is cleared/removed. / [RU] DeconstructScriptObject: уничтожает/останавливает скриптовый объект/поток оружия при очистке/удалении.
	virtual void			DeconstructScriptObject( void );
	/* [EN] SetState: switches weapon script/animation state by name with blend frames; triggers firing/reload/idle weapon animations. [RU] SetState: переключает скриптовое/анимационное состояние оружия по имени с кадрами смешивания; запускает анимации стрельбы/перезарядки/idle. @param statename [EN] State/function name / [RU] Имя состояния/функции @param blendFrames [EN] Blend frames / [RU] Кадры смешивания */
	void					SetState( const char *statename, int blendFrames );
	// [EN] UpdateScript: per-frame update of weapon script state/animation completion; drives scripted weapon behavior. / [RU] UpdateScript: покадровое обновление скриптового состояния/завершения анимаций оружия; двигает поведение оружия.
	void					UpdateScript( void );
	// [EN] EnterCinematic: puts weapon into cinematic mode (hidden/lowered/no input) for cutscenes; affects player view/control. / [RU] EnterCinematic: переводит оружие в режим катсцены (скрыто/опущено/без ввода); влияет на вид/управление игрока.
	void					EnterCinematic( void );
	// [EN] ExitCinematic: leaves cinematic mode, restoring weapon visibility/state after cutscene. / [RU] ExitCinematic: выходит из режима катсцены, возвращая видимость/состояние оружия.
	void					ExitCinematic( void );
	// [EN] NetCatchup: synchronizes local weapon state with network/snapshot state after join/lag; keeps multiplayer weapon consistent. / [RU] NetCatchup: синхронизирует локальное состояние оружия с сетью/снапшотом после подключения/лага; согласует оружие в мультиплеере.
	void					NetCatchup( void );

	// Visual presentation
	/* [EN] PresentWeapon: positions/draws view or world weapon model each frame (showViewModel selects first-person or third-person); affects player-visible weapon. [RU] PresentWeapon: размещает/рисует видовую или мировую модель оружия каждый кадр (showViewModel — от первого или третьего лица); влияет на видимое оружие. @param showViewModel [EN] True to render first-person model / [RU] true для вида от первого лица */
	void					PresentWeapon( bool showViewModel );
	// [EN] GetZoomFov: returns zoom field-of-view for this weapon (if it has zoom); changes player's zoomed view. / [RU] GetZoomFov: возвращает FOV приближения оружия (если есть зум); меняет увеличенный обзор игрока. / @return [EN] Zoom FOV / [RU] FOV зума
	int						GetZoomFov( void );
	/* [EN] GetWeaponAngleOffsets: returns bob/angle sway parameters (average, scale, max) for view weapon animation; affects weapon sway while moving. [RU] GetWeaponAngleOffsets: возвращает параметры покачивания/углов (average, scale, max) для анимации оружия; влияет на покачивание при движении. @param average [EN] Average angle offset / [RU] Среднее смещение @param scale [EN] Sway scale / [RU] Масштаб покачивания @param max [EN] Maximum offset / [RU] Максимум */
	void					GetWeaponAngleOffsets( int *average, float *scale, float *max );
	/* [EN] GetWeaponTimeOffsets: returns time-based bob/sway offsets for weapon presentation; affects idle/walk weapon motion. [RU] GetWeaponTimeOffsets: возвращает временные смещения покачивания оружия; влияет на движение оружия в покое/ходьбе. @param time [EN] Time phase / [RU] Фаза времени @param scale [EN] Scale / [RU] Масштаб */
	void					GetWeaponTimeOffsets( float *time, float *scale );
	/* [EN] BloodSplat: spawns blood splat effect on screen when melee/hit draws blood (size controls amount); visual combat feedback. [RU] BloodSplat: создаёт брызги крови на экране при ударе/кровотечении (размер задаёт количество); визуальная обратная связь боя. @param size [EN] Splat size / [RU] Размер брызг @return [EN] True if spawned / [RU] true если создано */
	bool					BloodSplat( float size );

	// Ammo
	/* [EN] GetAmmoNumForName: static mapping from ammo name ("ammo_bullets") to numeric ammo type; used by scripts/defs; -1 if unknown. [RU] GetAmmoNumForName: статическое соответствие имени патронов ("ammo_bullets") числовому типу; для скриптов/описаний; -1 если неизвестно. @param ammoname [EN] Ammo name / [RU] Имя патронов @return [EN] Ammo type index / [RU] Индекс типа */
	static ammo_t			GetAmmoNumForName( const char *ammoname );
	/* [EN] GetAmmoNameForNum: static mapping from numeric ammo type to its entityDef name; used for HUD/scripts; NULL if invalid. [RU] GetAmmoNameForNum: статическое соответствие числового типа патронов имени entityDef; для HUD/скриптов; NULL при ошибке. @param ammonum [EN] Ammo type / [RU] Тип патронов @return [EN] Name or NULL / [RU] Имя или NULL */
	static const char		*GetAmmoNameForNum( ammo_t ammonum );
	/* [EN] GetAmmoPickupNameForNum: static mapping from ammo type to pickup item name (ammo box); used when spawning pickups/HUD. [RU] GetAmmoPickupNameForNum: соответствие типа патронов имени подбираемого предмета (коробки); для спавна патронов/HUD. @param ammonum [EN] Ammo type / [RU] Тип патронов @return [EN] Pickup name / [RU] Имя предмета */
	static const char		*GetAmmoPickupNameForNum( ammo_t ammonum );
	// [EN] GetAmmoType: returns ammo type used by this weapon definition; determines which player ammo pool is spent. / [RU] GetAmmoType: возвращает тип патронов оружия; определяет, из какого запаса игрока тратятся патроны. / @return [EN] Ammo type / [RU] Тип патронов
	ammo_t					GetAmmoType( void ) const;
	// [EN] AmmoAvailable: returns total ammo available for this weapon (including clip/backpack/owner pool); 0 if empty. / [RU] AmmoAvailable: возвращает общее доступное количество патронов для оружия (магазин/запас/рюкзак); 0 если пусто. / @return [EN] Available ammo / [RU] Доступно патронов
	int						AmmoAvailable( void ) const;
	// [EN] AmmoInClip: returns current ammo loaded in the weapon clip; shown on HUD. / [RU] AmmoInClip: возвращает текущее число патронов в магазине; показывается на HUD. / @return [EN] Ammo in clip / [RU] Патронов в магазине
	int						AmmoInClip( void ) const;
	// [EN] ResetAmmoClip: resets clip count to weapon defaults (on pickup/switch/reload init); affects starting ammo in magazine. / [RU] ResetAmmoClip: сбрасывает магазин к значениям оружия по умолчанию (при подборе/переключении); влияет на стартовые патроны в магазине.
	void					ResetAmmoClip( void );
	// [EN] ClipSize: returns magazine capacity (0 = no reload); limits ammoInClip and reload amount. / [RU] ClipSize: возвращает вместимость магазина (0 = без перезарядки); ограничивает патроны в магазине/перезарядку. / @return [EN] Clip capacity / [RU] Ёмкость магазина
	int						ClipSize( void ) const;
	// [EN] LowAmmo: returns threshold below which HUD shows low-ammo warning; affects player resource feedback. / [RU] LowAmmo: возвращает порог, ниже которого HUD показывает предупреждение о малом запасе; влияет на информирование игрока. / @return [EN] Low ammo threshold / [RU] Порог малого запаса
	int						LowAmmo( void ) const;
	// [EN] AmmoRequired: returns ammo spent per shot (0 means weapon needs no ammo); controls firing availability. / [RU] AmmoRequired: возвращает расход патронов за выстрел (0 — оружие не требует патронов); определяет возможность стрельбы. / @return [EN] Ammo per shot / [RU] Патронов на выстрел
	int						AmmoRequired( void ) const;

	/* [EN] WriteToSnapshot: writes weapon network state (status/ammo/firing/reload state) into snapshot delta for multiplayer sync. [RU] WriteToSnapshot: записывает сетевое состояние оружия (статус/патроны/огонь/перезарядка) в дельту снапшота для мультиплеера. @param msg [EN] Snapshot message / [RU] Сообщение снапшота */
	virtual void			WriteToSnapshot( idBitMsgDelta &msg ) const;
	/* [EN] ReadFromSnapshot: reads weapon network state from snapshot on clients, updating status/ammo/anim/effects to match server. [RU] ReadFromSnapshot: читает сетевое состояние оружия из снапшота на клиентах, обновляя статус/патроны/анимации/эффекты по серверу. @param msg [EN] Snapshot message / [RU] Сообщение снапшота */
	virtual void			ReadFromSnapshot( const idBitMsgDelta &msg );

	// [EN] Weapon network event IDs: EVENT_RELOAD (start reload), EVENT_ENDRELOAD (finish reload), EVENT_CHANGESKIN (skin change), EVENT_MAXEVENTS marker. / [RU] Сетевые события оружия: EVENT_RELOAD (начало перезарядки), EVENT_ENDRELOAD (конец перезарядки), EVENT_CHANGESKIN (смена скина), EVENT_MAXEVENTS — граница.
	enum {
		EVENT_RELOAD = idEntity::EVENT_MAXEVENTS,
		EVENT_ENDRELOAD,
		EVENT_CHANGESKIN,
		EVENT_MAXEVENTS
	};
	/* [EN] ClientReceiveEvent: handles server weapon events on clients (reload/end reload/skin change); keeps multiplayer weapon visuals/sounds in sync. [RU] ClientReceiveEvent: обрабатывает сетевые события оружия на клиентах (перезарядка/конец/скин); синхронизирует вид/звук в мультиплеере. @param event [EN] Event id / [RU] Id события @param time [EN] Game time / [RU] Время @param msg [EN] Message data / [RU] Данные @return [EN] True if handled / [RU] true если обработано */
	virtual bool			ClientReceiveEvent( int event, int time, const idBitMsg &msg );

	// [EN] ClientPredictionThink: per-frame client-side weapon prediction (timers/firing/raise/reload) so local player sees smooth weapon response before server confirm. / [RU] ClientPredictionThink: покадровое клиентское предсказание оружия (таймеры/огонь/подъём/перезарядка) для плавного отклика до сервера.
	virtual void			ClientPredictionThink( void );

private:
	// script control
	// [EN] Script-controlled attack request flag: true while attack/fire is held/wanted; weapon script reads it to fire. / [RU] Скриптовый флаг атаки: true пока атака/огонь запрошены; скрипт оружия читает его для выстрела.
	idScriptBool			WEAPON_ATTACK;
	// [EN] Script-controlled reload request flag; weapon script starts reload when set. / [RU] Скриптовый флаг запроса перезарядки; скрипт оружия запускает перезарядку.
	idScriptBool			WEAPON_RELOAD;
	// [EN] Network reload request flag (from net event/owner) processed by weapon script. / [RU] Сетевой флаг запроса перезарядки, обрабатываемый скриптом оружия.
	idScriptBool			WEAPON_NETRELOAD;
	// [EN] Network end-reload flag: tells script reload finished/changed by network. / [RU] Сетевой флаг конца перезарядки: сообщает скрипту о завершении/изменении перезарядки.
	idScriptBool			WEAPON_NETENDRELOAD;
	// [EN] Network firing flag: whether weapon is firing in network context; synced to clients. / [RU] Сетевой флаг стрельбы: состояние огня в сети; синхронизируется клиентам.
	idScriptBool			WEAPON_NETFIRING;
	// [EN] Script flag requesting weapon raise (play raise animation/status). / [RU] Скриптовый флаг запроса подъёма оружия (анимация/статус подъёма).
	idScriptBool			WEAPON_RAISEWEAPON;
	// [EN] Script flag requesting weapon lower (play lowering/holster animation). / [RU] Скриптовый флаг запроса опускания оружия (анимация/статус опускания).
	idScriptBool			WEAPON_LOWERWEAPON;
	// [EN] Current weapon status (ready/out-of-ammo/reload/holstered/rising/lowering); drives input, script and animation transitions. / [RU] Текущий статус оружия (ready/out-of-ammo/reload/holstered/rising/lowering); управляет вводом, скриптом и анимацией.
	weaponStatus_t			status;
	// [EN] Script/anim thread associated with this weapon; executes weapon script state machine and callbacks. / [RU] Поток скрипта/анимации оружия; исполняет автомат состояний и колбэки скрипта оружия.
	idThread *				thread;
	// [EN] Current weapon script state name; drives firing/reload/idle animation scripts. / [RU] Имя текущего скриптового состояния оружия; управляет анимациями стрельбы/перезарядки/idle.
	idStr					state;
	// [EN] Desired next script state name; UpdateScript switches to it when possible. / [RU] Желаемое следующее скриптовое состояние; UpdateScript переключается на него при возможности.
	idStr					idealState;
	// [EN] Number of animation blend frames for weapon state transitions. / [RU] Число кадров смешивания анимаций при переходах состояний оружия.
	int						animBlendFrames;
	// [EN] Game time (ms) when current animation finishes; AnimDone checks it. / [RU] Время игры (мс) окончания текущей анимации; проверяется AnimDone.
	int						animDoneTime;
	// [EN] True if weapon entity/model is linked into world; IsLinked returns it. / [RU] true если сущность/модель оружия связана с миром; возвращается IsLinked.
	bool					isLinked;

	// precreated projectile
	// [EN] Precreated projectile entity template/instance used to launch weapon projectiles without repeated allocations; NULL when none. / [RU] Предварительно созданная сущность-снаряд (шаблон/экземпляр) для запуска снарядов оружия без повторных выделений; NULL если нет.
	idEntity				*projectileEnt;

	// [EN] Owning player pointer (not owned by weapon); determines owner ammo/aim/view and weapon drops. / [RU] Указатель игрока-владельца (не владеет оружием); определяет патроны/прицел/вид и выпадение оружия.
	idPlayer *				owner;
	// [EN] Weak pointer to the animated world model entity shown in third-person/world (separate from view model). / [RU] Безопасный указатель на анимированную мировую модель в мире/от третьего лица (отдельно от видовой модели).
	idEntityPtr<idAnimatedEntity>	worldModel;

	// hiding (for GUIs and NPCs)
	// [EN] Game time (ms) when GUI/NPC hide animation is evaluated (hide weapon for HUD/cutscene rendering). / [RU] Время игры (мс), когда оценивается скрытие для GUI/NPC (скрытие оружия для HUD/катсцен).
	int						hideTime;
	// [EN] Distance threshold at which weapon starts hiding from view (GUI/close clipping). / [RU] Дистанция, на которой оружие начинает скрываться из вида (GUI/ближнее отсечение).
	float					hideDistance;
	// [EN] Game time (ms) when current hide transition started. / [RU] Время игры (мс) начала текущего скрытия.
	int						hideStartTime;
	// [EN] Interpolation start value (hide progress) for hide animation. / [RU] Начальное значение интерполяции (прогресс скрытия).
	float					hideStart;
	// [EN] Interpolation end value for hide animation. / [RU] Конечное значение интерполяции скрытия.
	float					hideEnd;
	// [EN] Vertical/position offset applied when hiding weapon from view. / [RU] Смещение позиции при скрытии оружия из вида.
	float					hideOffset;
	// [EN] True while weapon is currently in hidden-under-GUI state. / [RU] true, пока оружие скрыто из-за GUI.
	bool					hide;
	// [EN] True if weapon is disabled (cannot fire/raise/reload) by script/event. / [RU] true если оружие отключено (нельзя стрелять/поднять/перезарядить) скриптом/событием.
	bool					disabled;

	// berserk
	// [EN] Berserk mode flag/time (0 normal; melee/power-up state affects weapon behavior/damage/animation). / [RU] Флаг/время режима берсерка (0 — обычный; усиливает ближний бой/поведение/анимацию оружия).
	int						berserk;

	// these are the player render view parms, which include bobbing
	// [EN] Player render view origin (camera/eye position including bobbing) used to position view weapon. / [RU] Позиция вида игрока (камера/глаза с покачиванием) для размещения видового оружия.
	idVec3					playerViewOrigin;
	// [EN] Player render view axis (view orientation) used to orient view weapon. / [RU] Ось вида игрока для ориентации видового оружия.
	idMat3					playerViewAxis;

	// the view weapon render entity parms
	// [EN] View weapon render origin (position of first-person model in view space). / [RU] Позиция видовой модели оружия в пространстве вида.
	idVec3					viewWeaponOrigin;
	// [EN] View weapon render axis (orientation of first-person model). / [RU] Ось видовой модели оружия.
	idMat3					viewWeaponAxis;

	// the muzzle bone's position, used for launching projectiles and trailing smoke
	// [EN] World-space muzzle bone position; origin for projectiles/smoke/flash. / [RU] Позиция сустава дула в мире; точка старта снарядов/дыма/вспышки.
	idVec3					muzzleOrigin;
	// [EN] World-space muzzle bone orientation; direction for projectiles/smoke/flash. / [RU] Ориентация сустава дула; направление снарядов/дыма/вспышки.
	idMat3					muzzleAxis;

	// [EN] Extra push velocity inherited from owner movement; added to launched projectiles. / [RU] Дополнительная скорость от движения владельца; прибавляется к снарядам.
	idVec3					pushVelocity;

	// weapon definition
	// we maintain local copies of the projectile and brass dictionaries so they
	// do not have to be copied across the DLL boundary when entities are spawned
	// [EN] Weapon entityDef declaration describing all weapon properties; loaded in GetWeaponDef. / [RU] Описание entityDef оружия со всеми свойствами; загружается в GetWeaponDef.
	const idDeclEntityDef *	weaponDef;
	// [EN] Melee attack entityDef declaration (if weapon has melee); governs melee damage/effects. / [RU] Описание entityDef ближней атаки (если есть); задаёт урон/эффекты ближнего боя.
	const idDeclEntityDef *	meleeDef;
	// [EN] Local copy of projectile spawn dictionary so projectiles spawn without crossing DLL boundary; determines projectile behavior. / [RU] Локальная копия словаря снаряда, чтобы спавн не пересекал границу DLL; определяет поведение снаряда.
	idDict					projectileDict;
	// [EN] Melee attack range in world units; whether player's swing reaches/hits enemies. / [RU] Дальность ближней атаки в мировых юнитах; достаёт ли удар до врага.
	float					meleeDistance;
	// [EN] Melee definition name used for damage/effects; empty if no melee. / [RU] Имя описания ближнего боя для урона/эффектов; пусто если нет.
	idStr					meleeDefName;
	// [EN] Local copy of brass/ejected-shell spawn dictionary; controls shell casing entity when firing. / [RU] Локальная копия словаря гильзы; задаёт сущность гильзы при выстреле.
	idDict					brassDict;
	// [EN] Delay in ms before brass is ejected after shot (shell casing timing). / [RU] Задержка в мс перед выбросом гильзы после выстрела.
	int						brassDelay;
	// [EN] GUI/HUD icon name/path for this weapon; shown in weapon selector/HUD. / [RU] Имя/путь иконки GUI/HUD оружия; показывается в выборе оружия/HUD.
	idStr					icon;

	// view weapon gui light
	// [EN] Render light for weapon GUI/model illumination (first-person light in GUI space); affects weapon brightness. / [RU] Свет рендера для освещения модели оружия в GUI/виде; влияет на яркость оружия.
	renderLight_t			guiLight;
	// [EN] Render-world handle for guiLight; used to update/remove light. / [RU] Хэндл guiLight в мире рендера; для обновления/удаления света.
	int						guiLightHandle;

	// muzzle flash
	// [EN] Muzzle flash light positioned on view weapon bone; illuminates scene when firing first-person. / [RU] Свет вспышки дула на суставе видовой модели; освещает сцену при выстреле от первого лица.
	renderLight_t			muzzleFlash;		// positioned on view weapon bone
	// [EN] Render-world handle for view muzzleFlash light. / [RU] Хэндл света видовой вспышки в мире рендера.
	int						muzzleFlashHandle;

	// [EN] Muzzle flash light positioned on world weapon bone (third-person/NPC firing). / [RU] Свет вспышки дула на суставе мировой модели (третье лицо/NPC).
	renderLight_t			worldMuzzleFlash;	// positioned on world weapon bone
	// [EN] Render-world handle for world muzzleFlash light. / [RU] Хэндл света мировой вспышки в мире рендера.
	int						worldMuzzleFlashHandle;

	// [EN] RGB color of muzzle flash light/shader; determines flash tint. / [RU] RGB-цвет вспышки дула; задаёт оттенок вспышки.
	idVec3					flashColor;
	// [EN] Game time (ms) when muzzle flash ends/turns off. / [RU] Время игры (мс) окончания вспышки дула.
	int						muzzleFlashEnd;
	// [EN] Duration/timing value for muzzle flash effect (ms); controls how long flash stays. / [RU] Длительность вспышки в мс; управляет временем горения.
	int						flashTime;
	// [EN] True while weapon light/muzzle flash is currently on. / [RU] true, пока свет/вспышка оружия включены.
	bool					lightOn;
	// [EN] True when firing should be silent (no sound/flash) for scripts/stealth/events. / [RU] true когда выстрел должен быть беззвучным (без звука/вспышки) для скриптов/событий.
	bool					silent_fire;
	// [EN] True if weapon is allowed to be dropped by owner; CanDrop/DropItem check it. / [RU] true если оружие можно выронить; проверяется CanDrop/DropItem.
	bool					allowDrop;

	// effects
	// [EN] True if current attack has spawned a screen blood splat (prevents duplicates during melee hit). / [RU] true если текущая атака уже создала брызги крови на экране (защита от дублей).
	bool					hasBloodSplat;

	// weapon kick
	// [EN] Game time (ms) when weapon kick/recoil ends. / [RU] Время игры (мс) окончания отдачи оружия.
	int						kick_endtime;
	// [EN] Time in ms over which muzzle kick rises (recoil animation timing). / [RU] Время в мс нарастания отдачи дула.
	int						muzzle_kick_time;
	// [EN] Maximum time in ms for muzzle kick/recovery animation. / [RU] Максимальное время отдачи/восстановления в мс.
	int						muzzle_kick_maxtime;
	// [EN] Euler angles applied to weapon model for muzzle kick (recoil rotation). / [RU] Углы Эйлера отдачи модели оружия (поворот при выстреле).
	idAngles				muzzle_kick_angles;
	// [EN] Position offset applied to weapon model for muzzle kick (view punch); changes aimed view/weapon position. / [RU] Смещение модели оружия при отдаче (толчок вида); меняет положение оружия/прицела.
	idVec3					muzzle_kick_offset;

	// [EN] Current ammo type index spent by this weapon; links to player's ammo pool. / [RU] Индекс типа патронов, расходуемых оружием; связь с запасом игрока.
	// ammo management
	ammo_t					ammoType;
	// [EN] Ammo consumed per shot (0 means weapon doesn't use ammo); defines whether firing is possible. / [RU] Расход патронов за выстрел (0 — оружие не использует патроны); определяет возможность стрельбы.
	int						ammoRequired;		// amount of ammo to use each shot.  0 means weapon doesn't need ammo.
	// [EN] Magazine capacity (0 means no reload); maximum ammoInClip and reload target. / [RU] Вместимость магазина (0 — без перезарядки); максимум патронов в магазине при перезарядке.
	int						clipSize;			// 0 means no reload
	// [EN] Current ammo loaded in the weapon magazine; decremented on each shot, shown on HUD. / [RU] Текущие патроны в магазине; уменьшаются при выстреле, показываются в HUD.
	int						ammoClip;
	// [EN] Threshold of clip ammo at which low-ammo sound/warning plays (snd_...); affects player warning feedback. / [RU] Порог патронов в магазине, при котором играет предупреждение о малом запасе; влияет на оповещение игрока.
	int						lowAmmo;			// if ammo in clip hits this threshold, snd_
	// [EN] True if clip reduction depends on launch power setting when a projectile is launched (power ammo behavior); changes ammo cost. / [RU] true если расход магазина зависит от силы запуска снаряда; меняет расход патронов.
	bool					powerAmmo;			// true if the clip reduction is a factor of the power setting when
												// a projectile is launched
	// mp client
	// [EN] True while this weapon is firing in multiplayer client prediction/network state. / [RU] true, пока оружие стреляет в клиентском предсказании/сетевом состоянии мультиплеера.
	bool					isFiring;

	// zoom
	// [EN] Per-weapon zoom field-of-view (degrees) used when aiming; changes FOV. / [RU] FOV приближения оружия (градусы); меняет обзор при прицеливании.
    int						zoomFov;			// variable zoom fov per weapon

	// joints from models
	// [EN] View-model joint handle of the barrel (projectile/smoke origin). / [RU] Хэндл сустава дула видовой модели (точка старта снаряда/дыма).
	jointHandle_t			barrelJointView;
	// [EN] View-model joint handle of muzzle flash attachment. / [RU] Хэндл сустава вспышки дула видовой модели.
	jointHandle_t			flashJointView;
	// [EN] View-model joint handle where brass/shells are ejected. / [RU] Хэндл сустава выброса гильз видовой модели.
	jointHandle_t			ejectJointView;
	// [EN] View-model joint handle for the GUI/weapon light attachment. / [RU] Хэндл сустава для света/фонаря видовой модели.
	jointHandle_t			guiLightJointView;
	// [EN] View-model joint handle for the vent light (weapon vents glow/heat). / [RU] Хэндл сустава света вентиляции (свечение/нагрев оружия).
	jointHandle_t			ventLightJointView;

	// [EN] World-model joint handle of muzzle flash. / [RU] Хэндл сустава вспышки дула мировой модели.
	jointHandle_t			flashJointWorld;
	// [EN] World-model joint handle of barrel (projectile origin). / [RU] Хэндл сустава дула мировой модели (старт снаряда).
	jointHandle_t			barrelJointWorld;
	// [EN] World-model joint handle where brass/shells eject. / [RU] Хэндл сустава выброса гильз мировой модели.
	jointHandle_t			ejectJointWorld;

	// sound
	// [EN] Looping sound shader for weapon hum/idle (e.g. chainsaw/plasma); NULL if none. / [RU] Звуковой шейдер постоянного звука оружия (idle/гул); NULL если нет.
	const idSoundShader *	sndHum;

	// new style muzzle smokes
	// [EN] Smoke particle declaration emitted from muzzle when firing; NULL if weapon doesn't smoke. / [RU] Объявление частиц дыма дула при выстреле; NULL если оружие не дымит.
	const idDeclParticle *	weaponSmoke;			// null if it doesn't smoke
	// [EN] Game time (ms) when muzzle smoke started; controls smoke emission lifetime. / [RU] Время игры (мс) старта дыма дула; управляет временем эмиссии дыма.
	int						weaponSmokeStartTime;	// set to gameLocal.time every weapon fire
	// [EN] True if smoke is continuous while weapon is active (e.g. chainsaw); affects smoke emission logic. / [RU] true если дым непрерывный во время работы оружия (например, бензопила); влияет на эмиссию дыма.
	bool					continuousSmoke;		// if smoke is continuous ( chainsaw )
	// [EN] Particle declaration for melee strike smoke when weapon hits something. / [RU] Объявление частиц дыма удара при попадании оружия ближнего боя.
	const idDeclParticle *  strikeSmoke;			// striking something in melee
	// [EN] Game time (ms) when melee strike smoke started. / [RU] Время игры (мс) старта дыма удара.
	int						strikeSmokeStartTime;	// timing
	// [EN] World position of the last melee strike; used to spawn strike effects correctly. / [RU] Мировая позиция последнего удара ближнего боя; для эффектов удара.
	idVec3					strikePos;				// position of last melee strike
	// [EN] Orientation of the last melee strike; used to orient strike effects. / [RU] Ориентация последнего удара; для ориентации эффектов.
	idMat3					strikeAxis;				// axis of last melee strike
	// [EN] Game time (ms) for next melee strike effect/sound/decal; throttles repeated hit effects. / [RU] Время игры (мс) следующего эффекта/звука/декали удара; ограничивает частоту эффектов.
	int						nextStrikeFx;			// used for sound and decal ( may use for strike smoke too )

	// nozzle effects
	// [EN] True if this weapon uses nozzle effects (shader parms/glow at rest/firing); changes muzzle glow visuals. / [RU] true если оружие использует эффекты сопла (шейдерные параметры/свечение); меняет визуал свечения дула.
	bool					nozzleFx;			// does this use nozzle effects ( parm5 at rest, parm6 firing )
										// this also assumes a nozzle light atm
	// [EN] Time in ms to fade between nozzle effect states (rest/firing). / [RU] Время в мс перехода между состояниями эффекта сопла (покой/огонь).
	int						nozzleFxFade;		// time it takes to fade between the effects
	// [EN] Game time (ms) of last attack; used to animate nozzle glow/firing effects. / [RU] Время игры (мс) последней атаки; для анимации свечения/огня сопла.
	int						lastAttack;			// last time an attack occured
	// [EN] Render light for nozzle glow (dynamic light at weapon muzzle/nozzle). / [RU] Свет рендера свечения сопла (динамический свет у дула/сопла).
	renderLight_t			nozzleGlow;			// nozzle light
	// [EN] Render-world handle for nozzleGlow light. / [RU] Хэндл света nozzleGlow в мире рендера.
	int						nozzleGlowHandle;	// handle for nozzle light

	// [EN] RGB color of nozzle glow light/shader. / [RU] RGB-цвет свечения сопла.
	idVec3					nozzleGlowColor;	// color of the nozzle glow
	// [EN] Material/shader used for nozzle glow effect. / [RU] Материал/шейдер для эффекта свечения сопла.
	const idMaterial *		nozzleGlowShader;	// shader for glow light
	// [EN] Radius of nozzle glow light in world units. / [RU] Радиус света свечения сопла в мировых юнитах.
	float					nozzleGlowRadius;	// radius of glow light

	// weighting for viewmodel angles
	// [EN] Number of samples averaged for view-weapon angle offsets (bob smoothing). / [RU] Число усредняемых отсчётов углов видового оружия (сглаживание покачивания).
	int						weaponAngleOffsetAverages;
	// [EN] Scale applied to weapon angle offsets (bob amplitude). / [RU] Масштаб угловых смещений оружия (амплитуда покачивания).
	float					weaponAngleOffsetScale;
	// [EN] Maximum weapon angle offset (clamps bob/sway). / [RU] Максимальное угловое смещение оружия (ограничение покачивания).
	float					weaponAngleOffsetMax;
	// [EN] Time offset used by weapon bob/sway calculation. / [RU] Временное смещение для расчёта покачивания оружия.
	float					weaponOffsetTime;
	// [EN] Scale applied to weapon time offsets (bob speed/amplitude). / [RU] Масштаб временных смещений оружия (скорость/амплитуда покачивания).
	float					weaponOffsetScale;

	// flashlight
	// [EN] AlertMonsters: when weapon flashlight/light turns on, alerts nearby monsters/AI to player presence; affects stealth/AI awareness. / [RU] AlertMonsters: при включении фонаря/света оружия оповещает ближайших монстров/ИИ о присутствии игрока; влияет на скрытность/ИИ.
	void					AlertMonsters( void );

	// Visual presentation
	/* [EN] InitWorldModel: creates/binds the world-model entity for third-person/NPC view of the weapon from entityDef; visual world representation. [RU] InitWorldModel: создаёт/привязывает мировую модель оружия для третьего лица/NPC из entityDef; видимое представление оружия в мире. @param def [EN] Weapon entityDef / [RU] Описание оружия */
	void					InitWorldModel( const idDeclEntityDef *def );
	// [EN] MuzzleFlashLight: turns muzzle flash light on/off and updates its shader/position when firing; visible firing light. / [RU] MuzzleFlashLight: включает/выключает свет вспышки дула и обновляет его шейдер/позицию при выстреле; видимый свет выстрела.
	void					MuzzleFlashLight( void );
	/* [EN] MuzzleRise: computes muzzle rise/recoil offset/axis after firing (weapon kicks upward); affects aim and visible recoil. [RU] MuzzleRise: вычисляет подброс/отдачу дула после выстрела; влияет на прицел и видимую отдачу. @param origin [EN] Muzzle origin / [RU] Позиция дула @param axis [EN] Muzzle axis / [RU] Ось дула */
	void					MuzzleRise( idVec3 &origin, idMat3 &axis );
	// [EN] UpdateNozzleFx: updates nozzle glow/fade shader parameters each frame based on firing state; visual muzzle effects. / [RU] UpdateNozzleFx: обновляет параметры свечения/затухания сопла каждый кадр по состоянию огня; визуальные эффекты дула.
	void					UpdateNozzleFx( void );
	// [EN] UpdateFlashPosition: positions muzzle flash lights at correct weapon bones/joints each frame; aligns light with gun. / [RU] UpdateFlashPosition: размещает свет вспышки на нужных суставах оружия каждый кадр; выравнивает свет с оружием.
	void					UpdateFlashPosition( void );

	// script events
	// [EN] Event_Clear: script event clearing weapon definition/state; detaches current weapon data. / [RU] Event_Clear: скриптовое событие очистки описания/состояния оружия; отвязывает данные оружия.
	void					Event_Clear( void );
	// [EN] Event_GetOwner: script event returning weapon owner player entity to script. / [RU] Event_GetOwner: скриптовое событие возврата сущности игрока-владельца в скрипт.
	void					Event_GetOwner( void );
	/* [EN] Event_WeaponState: script event switching weapon to named script/animation state with blend frames. [RU] Event_WeaponState: событие переключения оружия в именованное скриптовое/анимационное состояние. @param statename [EN] State name / [RU] Имя состояния @param blendFrames [EN] Blend frames / [RU] Кадры смешивания */
	void					Event_WeaponState( const char *statename, int blendFrames );
	/* [EN] Event_SetWeaponStatus: script event directly forcing weaponStatus_t value (ready/out-of-ammo/reload/holstered/rising/lowering). [RU] Event_SetWeaponStatus: событие прямого задания статуса оружия weaponStatus_t. @param newStatus [EN] New status value / [RU] Новый статус */
	void					Event_SetWeaponStatus( float newStatus );
	// [EN] Event_WeaponReady: script event reporting/setting weapon ready status (can fire). / [RU] Event_WeaponReady: событие статуса готовности оружия (можно стрелять).
	void					Event_WeaponReady( void );
	// [EN] Event_WeaponOutOfAmmo: script event setting out-of-ammo status (empty warning). / [RU] Event_WeaponOutOfAmmo: событие статуса «нет патронов».
	void					Event_WeaponOutOfAmmo( void );
	// [EN] Event_WeaponReloading: script event setting reloading status/animation. / [RU] Event_WeaponReloading: событие статуса/анимации перезарядки.
	void					Event_WeaponReloading( void );
	// [EN] Event_WeaponHolstered: script event setting holstered/put-away status. / [RU] Event_WeaponHolstered: событие статуса «оружие убрано».
	void					Event_WeaponHolstered( void );
	// [EN] Event_WeaponRising: script event setting weapon rising/raise status. / [RU] Event_WeaponRising: событие статуса подъёма оружия.
	void					Event_WeaponRising( void );
	// [EN] Event_WeaponLowering: script event setting weapon lowering status. / [RU] Event_WeaponLowering: событие статуса опускания оружия.
	void					Event_WeaponLowering( void );
	/* [EN] Event_UseAmmo: script event consuming amount of owner ammo/clip for a shot; affects player ammo counts. [RU] Event_UseAmmo: событие списания amount патронов владельца/магазина за выстрел; меняет счётчики патронов игрока. @param amount [EN] Ammo amount / [RU] Количество патронов */
	void					Event_UseAmmo( int amount );
	/* [EN] Event_AddToClip: script event adding amount ammo to current clip (pickup/reload/debug); affects magazine count. [RU] Event_AddToClip: событие добавления amount патронов в магазин (подбор/перезарядка/отладка); меняет число в магазине. @param amount [EN] Ammo amount / [RU] Количество патронов */
	void					Event_AddToClip( int amount );
	// [EN] Event_AmmoInClip: script event returning current ammo in clip to script. / [RU] Event_AmmoInClip: событие возврата текущих патронов в магазине в скрипт.
	void					Event_AmmoInClip( void );
	// [EN] Event_AmmoAvailable: script event returning total available ammo for weapon to script. / [RU] Event_AmmoAvailable: событие возврата общего доступного запаса патронов в скрипт.
	void					Event_AmmoAvailable( void );
	// [EN] Event_TotalAmmoCount: script event returning total ammo count of owner for weapon type to script. / [RU] Event_TotalAmmoCount: событие возврата общего числа патронов владельца этого типа в скрипт.
	void					Event_TotalAmmoCount( void );
	// [EN] Event_ClipSize: script event returning magazine capacity to script. / [RU] Event_ClipSize: событие возврата размера магазина в скрипт.
	void					Event_ClipSize( void );
	/* [EN] Event_PlayAnim: script event playing a one-shot weapon animation by name on channel (raise/lower/fire/reload). [RU] Event_PlayAnim: событие проигрывания разовой анимации оружия по имени на канале (подъём/опускание/выстрел/перезарядка). @param channel [EN] Channel / [RU] Канал @param animname [EN] Animation name / [RU] Имя анимации */
	void					Event_PlayAnim( int channel, const char *animname );
	/* [EN] Event_PlayCycle: script event playing looping weapon animation by name on channel (idle/hum cycle). [RU] Event_PlayCycle: событие зацикленной анимации оружия по имени на канале (idle/цикл). @param channel [EN] Channel / [RU] Канал @param animname [EN] Animation name / [RU] Имя анимации */
	void					Event_PlayCycle( int channel, const char *animname );
	/* [EN] Event_AnimDone: script event checking/reporting whether weapon animation finished; drives script sequencing. [RU] Event_AnimDone: событие проверки/сообщения о завершении анимации оружия; управляет последовательностью скрипта. @param channel [EN] Channel / [RU] Канал @param blendFrames [EN] Blend frames / [RU] Кадры */
	void					Event_AnimDone( int channel, int blendFrames );
	/* [EN] Event_SetBlendFrames: script event setting weapon animation blend frames on channel. [RU] Event_SetBlendFrames: событие задания кадров смешивания анимации оружия. @param channel [EN] Channel / [RU] Канал @param blendFrames [EN] Blend frames / [RU] Кадры */
	void					Event_SetBlendFrames( int channel, int blendFrames );
	/* [EN] Event_GetBlendFrames: script event returning current weapon animation blend frames to script. [RU] Event_GetBlendFrames: событие возврата текущих кадров смешивания в скрипт. @param channel [EN] Channel / [RU] Канал */
	void					Event_GetBlendFrames( int channel );
	// [EN] Event_Next: script event asking weapon/player to switch to next weapon in inventory. / [RU] Event_Next: событие переключения на следующее оружие в инвентаре.
	void					Event_Next( void );
	/* [EN] Event_SetSkin: script event setting weapon skin/material by name; changes gun appearance. [RU] Event_SetSkin: событие задания скина/материала оружия по имени; меняет внешний вид. @param skinname [EN] Skin name / [RU] Имя скина */
	void					Event_SetSkin( const char *skinname );
	/* [EN] Event_Flashlight: script event toggling weapon flashlight/light on/off; changes lighting and monster alert. [RU] Event_Flashlight: событие включения/выключения фонаря оружия; меняет освещение и оповещение монстров. @param enable [EN] 1 to enable, 0 to disable / [RU] 1 — включить, 0 — выключить */
	void					Event_Flashlight( int enable );
	/* [EN] Event_GetLightParm: script event returning weapon light shader parameter parmnum to script. [RU] Event_GetLightParm: событие возврата шейдерного параметра света оружия parmnum в скрипт. @param parmnum [EN] Parameter index / [RU] Индекс параметра */
	void					Event_GetLightParm( int parmnum );
	/* [EN] Event_SetLightParm: script event setting weapon light shader parameter parmnum=value. [RU] Event_SetLightParm: событие задания шейдерного параметра света оружия parmnum=value. @param parmnum [EN] Parameter index / [RU] Индекс параметра @param value [EN] Value / [RU] Значение */
	void					Event_SetLightParm( int parmnum, float value );
	/* [EN] Event_SetLightParms: script event setting four weapon light shader parameters at once (color/intensity effects). [RU] Event_SetLightParms: событие одновременного задания четырёх шейдерных параметров света оружия. @param parm0 [EN] Parameter 0 / [RU] Параметр 0 @param parm1 [EN] Parameter 1 / [RU] Параметр 1 @param parm2 [EN] Parameter 2 / [RU] Параметр 2 @param parm3 [EN] Parameter 3 / [RU] Параметр 3 */
	void					Event_SetLightParms( float parm0, float parm1, float parm2, float parm3 );
	/* [EN] Event_LaunchProjectiles: script event firing num_projectiles projectiles with spread/fuse/launchPower/dmgPower; this is what actually shoots bullets/rockets from the weapon. [RU] Event_LaunchProjectiles: событие выстрела num_projectiles снарядов с разбросом/fuse/силой/уроном; именно это стреляет пулями/ракетами из оружия. @param num_projectiles [EN] Number of projectiles / [RU] Число снарядов @param spread [EN] Spread angle / [RU] Разброс @param fuseOffset [EN] Fuse offset / [RU] Смещение взрывателя @param launchPower [EN] Launch speed multiplier / [RU] Множитель скорости @param dmgPower [EN] Damage multiplier / [RU] Множитель урона */
	void					Event_LaunchProjectiles( int num_projectiles, float spread, float fuseOffset, float launchPower, float dmgPower );
	// [EN] Event_CreateProjectile: script event instantiating a projectile entity/definition for later launch; prepares projectiles. / [RU] Event_CreateProjectile: событие создания сущности/описания снаряда для последующего запуска; готовит снаряды.
	void					Event_CreateProjectile( void );
	// [EN] Event_EjectBrass: script event spawning ejected shell casing/brass entity with weapon motion; visible shell ejection. / [RU] Event_EjectBrass: событие спавна гильзы с движением оружия; видимый выброс гильз.
	void					Event_EjectBrass( void );
	// [EN] Event_Melee: script event performing melee attack/hit check in front of player; deals close-range damage/effects. / [RU] Event_Melee: событие выполнения ближней атаки/проверки удара перед игроком; наносит урон/эффекты вблизи.
	void					Event_Melee( void );
	// [EN] Event_GetWorldModel: script event returning world-model entity of weapon to script. / [RU] Event_GetWorldModel: событие возврата сущности мировой модели оружия в скрипт.
	void					Event_GetWorldModel( void );
	/* [EN] Event_AllowDrop: script event enabling/disabling weapon drop permission (allowDrop); affects whether player drops weapon on death/swap. [RU] Event_AllowDrop: событие разрешения/запрета выпадения оружия (allowDrop); влияет на выпадение при смерти/смене. @param allow [EN] 1 allow, 0 forbid / [RU] 1 разрешить, 0 запретить */
	void					Event_AllowDrop( int allow );
	// [EN] Event_AutoReload: script event requesting automatic reload when clip is empty; affects weapon convenience/behavior. / [RU] Event_AutoReload: событие запроса автоперезарядки при пустом магазине; влияет на удобство/поведение оружия.
	void					Event_AutoReload( void );
	// [EN] Event_NetReload: script/network event starting reload on network clients; syncs reload animation/state. / [RU] Event_NetReload: сетевое/скриптовое событие запуска перезарядки на клиентах; синхронизирует анимацию/статус.
	void					Event_NetReload( void );
	// [EN] Event_IsInvisible: script event returning whether weapon/owner is invisible (for hiding effects); affects visuals/stealth. / [RU] Event_IsInvisible: событие проверки невидимости оружия/владельца; влияет на визуал/скрытность.
	void					Event_IsInvisible( void );
	// [EN] Event_NetEndReload: script/network event finishing reload on clients; syncs end of reload state. / [RU] Event_NetEndReload: сетевое/скриптовое событие завершения перезарядки на клиентах; синхронизирует конец перезарядки.
	void					Event_NetEndReload( void );
};

/* [EN] IsLinked inline: returns true if the weapon entity/model is linked into the world (ready to use). [RU] IsLinked inline: возвращает true, если сущность/модель оружия связана с миром (готова к использованию). @return [EN] True if linked / [RU] true если связано */
ID_INLINE bool idWeapon::IsLinked( void ) {
	return isLinked;
}

/* [EN] IsWorldModelReady inline: returns true if the world-model entity exists for third-person/world rendering. [RU] IsWorldModelReady inline: true, если существует сущность мировой модели для отрисовки в мире/от третьего лица. @return [EN] True if world model exists / [RU] true если мировая модель есть */
ID_INLINE bool idWeapon::IsWorldModelReady( void ) {
	return ( worldModel.GetEntity() != NULL );
}

/* [EN] GetOwner inline: returns owning idPlayer pointer (or NULL). [RU] GetOwner inline: возвращает указатель игрока-владельца (или NULL). @return [EN] Owner player pointer / [RU] Указатель игрока-владельца */
ID_INLINE idPlayer* idWeapon::GetOwner( void ) {
	return owner;
}

// [EN] End of weapon header include guard. / [RU] Конец стража включения заголовка оружия.
#endif /* !__GAME_WEAPON_H__ */
