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

// [EN] Include guard: this header is included only once per translation unit.
// [RU] Защита от повторного включения: заголовок подключается один раз на единицу трансляции.
#ifndef __SYS_CVAR_H__
#define __SYS_CVAR_H__

// [EN] developer: master debug cvar; enables developer commands and extra diagnostics.
// [RU] developer: главный отладочный cvar; включает команды разработчика и дополнительную диагностику.
extern idCVar	developer;

// [EN] g_cinematic: non-zero while a cinematic (camera cutscene) is playing.
// [RU] g_cinematic: не ноль, пока проигрывается катсцена (кинематик).
extern idCVar	g_cinematic;
// [EN] g_cinematicMaxSkipTime: maximum time in seconds a cinematic may be skipped by the player.
// [RU] g_cinematicMaxSkipTime: максимальное время в секундах, на которое игрок может пропустить катсцену.
extern idCVar	g_cinematicMaxSkipTime;

// [EN] r_aspectRatio: forces the screen aspect ratio (0 = auto, 1 = 4:3, 2 = 16:9, 3 = 16:10).
// [RU] r_aspectRatio: принудительное соотношение сторон экрана (0 = авто, 1 = 4:3, 2 = 16:9, 3 = 16:10).
extern idCVar	r_aspectRatio;

// [EN] g_monsters: if 0, monsters are spawned but do not think or act.
// [RU] g_monsters: если 0, монстры создаются, но не думают и не действуют.
extern idCVar	g_monsters;
// [EN] g_decals: if 0, decals (bullet holes, blood marks) are not spawned.
// [RU] g_decals: если 0, декали (следы пуль, кровь) не создаются.
extern idCVar	g_decals;
// [EN] g_knockback: global scale of the knockback force applied to entities.
// [RU] g_knockback: глобальный масштаб силы отбрасывания, применяемой к сущностям.
extern idCVar	g_knockback;
// [EN] g_skill: current difficulty level (0 = easy ... 3 = nightmare); set when a map starts.
// [RU] g_skill: текущий уровень сложности (0 = легко ... 3 = кошмар); выставляется при старте карты.
extern idCVar	g_skill;
// [EN] g_gravity: gravity in game units per second squared (default 1066).
// [RU] g_gravity: гравитация в игровых юнитах на секунду в квадрате (по умолчанию 1066).
extern idCVar	g_gravity;
// [EN] g_skipFX: if non-zero, special effects are skipped (debug/speed-up).
// [RU] g_skipFX: если не ноль, спецэффекты пропускаются (отладка/ускорение).
extern idCVar	g_skipFX;
// [EN] g_skipParticles: if non-zero, particle systems are not spawned.
// [RU] g_skipParticles: если не ноль, системы частиц не создаются.
extern idCVar	g_skipParticles;
// [EN] g_bloodEffects: if 0, blood and gore effects are suppressed.
// [RU] g_bloodEffects: если 0, кровавые эффекты не показываются.
extern idCVar	g_bloodEffects;
// [EN] g_projectileLights: if non-zero, projectiles (fireballs, plasma) cast dynamic lights.
// [RU] g_projectileLights: если не ноль, снаряды (файрболы, плазма) дают динамический свет.
extern idCVar	g_projectileLights;
// [EN] g_doubleVision: global scale of the "double vision" screen effect when the player is hit.
// [RU] g_doubleVision: глобальный масштаб эффекта «двоения в глазах» при попадании по игроку.
extern idCVar	g_doubleVision;
// [EN] g_muzzleFlash: if 0, muzzle flash lights on weapons are disabled.
// [RU] g_muzzleFlash: если 0, вспышки выстрела на оружии отключены.
extern idCVar	g_muzzleFlash;

// [EN] g_disasm: if non-zero, dumps generated script bytecode in assembly form.
// [RU] g_disasm: если не ноль, выводит сгенерированный байткод скриптов в виде ассемблера.
extern idCVar	g_disasm;
// [EN] g_debugBounds: draws the bounding boxes of entities.
// [RU] g_debugBounds: рисует ограничивающие рамки сущностей.
extern idCVar	g_debugBounds;
// [EN] g_debugAnim: prints animation state changes (for all entities, or for one entity by number).
// [RU] g_debugAnim: печатает смену состояний анимации (для всех сущностей или для одной по номеру).
extern idCVar	g_debugAnim;
// [EN] g_debugMove: draws movement and trace information of physics objects.
// [RU] g_debugMove: рисует информацию о движении и трассировке физических объектов.
extern idCVar	g_debugMove;
// [EN] g_debugDamage: prints damage calculations (attacker, target, amount).
// [RU] g_debugDamage: печатает расчёт урона (атакующий, цель, величина).
extern idCVar	g_debugDamage;
// [EN] g_debugWeapon: prints weapon state machine transitions.
// [RU] g_debugWeapon: печатает переходы автомата состояний оружия.
extern idCVar	g_debugWeapon;
// [EN] g_debugScript: prints script thread starts/stops and callbacks.
// [RU] g_debugScript: печатает запуск/остановку потоков скриптов и колбэки.
extern idCVar	g_debugScript;
// [EN] g_debugMover: draws mover positions and prints mover state changes.
// [RU] g_debugMover: рисует положения движущихся объектов и печатает смену их состояний.
extern idCVar	g_debugMover;
// [EN] g_debugTriggers: prints trigger activations and their targets.
// [RU] g_debugTriggers: печатает срабатывания триггеров и их цели.
extern idCVar	g_debugTriggers;
// [EN] g_debugCinematic: prints cinematic start/stop events.
// [RU] g_debugCinematic: печатает запуск и остановку катсцен.
extern idCVar	g_debugCinematic;
// [EN] g_stopTime: freezes game time (entities stop thinking) while non-zero.
// [RU] g_stopTime: замораживает игровое время (сущности перестают думать), пока значение не ноль.
extern idCVar	g_stopTime;
// [EN] g_armorProtection: fraction of damage absorbed by armor in single player (0..1).
// [RU] g_armorProtection: доля урона, поглощаемая бронёй в одиночной игре (0..1).
extern idCVar	g_armorProtection;
// [EN] g_armorProtectionMP: same as g_armorProtection, but for multiplayer.
// [RU] g_armorProtectionMP: то же, что g_armorProtection, но для сетевой игры.
extern idCVar	g_armorProtectionMP;
// [EN] g_damageScale: global multiplier for all damage dealt and received.
// [RU] g_damageScale: глобальный множитель всего наносимого и получаемого урона.
extern idCVar	g_damageScale;
// [EN] g_useDynamicProtection: if non-zero, armor protection depends on the amount of armor left.
// [RU] g_useDynamicProtection: если не ноль, защита брони зависит от оставшегося запаса брони.
extern idCVar	g_useDynamicProtection;
// [EN] g_healthTakeTime: time in milliseconds between health decay ticks when the player is above the limit.
// [RU] g_healthTakeTime: время в миллисекундах между тиками убывания здоровья, когда игрок выше лимита.
extern idCVar	g_healthTakeTime;
// [EN] g_healthTakeAmt: health removed per decay tick.
// [RU] g_healthTakeAmt: сколько здоровья снимается за один тик убывания.
extern idCVar	g_healthTakeAmt;
// [EN] g_healthTakeLimit: health value above which health starts decaying.
// [RU] g_healthTakeLimit: значение здоровья, выше которого оно начинает убывать.
extern idCVar	g_healthTakeLimit;

// [EN] g_showPVS: draw the potentially visible set of the current area.
// [RU] g_showPVS: рисовать потенциально видимый набор (PVS) текущей области.
extern idCVar	g_showPVS;
// [EN] g_showTargets: highlight target entities.
// [RU] g_showTargets: подсвечивать сущности-цели.
extern idCVar	g_showTargets;
// [EN] g_showTriggers: highlight trigger entities.
// [RU] g_showTriggers: подсвечивать сущности-триггеры.
extern idCVar	g_showTriggers;
// [EN] g_showCollisionWorld: draw the world collision geometry.
// [RU] g_showCollisionWorld: рисовать геометрию столкновений мира.
extern idCVar	g_showCollisionWorld;
// [EN] g_showCollisionModels: draw collision models of entities.
// [RU] g_showCollisionModels: рисовать модели столкновений сущностей.
extern idCVar	g_showCollisionModels;
// [EN] g_showCollisionTraces: draw collision traces.
// [RU] g_showCollisionTraces: рисовать трассы столкновений.
extern idCVar	g_showCollisionTraces;
// [EN] g_maxShowDistance: maximum distance for the g_show* debug drawing.
// [RU] g_maxShowDistance: максимальная дальность отладочной отрисовки g_show*.
extern idCVar	g_maxShowDistance;
// [EN] g_showEntityInfo: print info about the entity under the crosshair.
// [RU] g_showEntityInfo: печатать сведения о сущности под прицелом.
extern idCVar	g_showEntityInfo;
// [EN] g_showviewpos: print the player view position and angles.
// [RU] g_showviewpos: печатать позицию и углы обзора игрока.
extern idCVar	g_showviewpos;
// [EN] g_showcamerainfo: print info about the active camera and spline.
// [RU] g_showcamerainfo: печатать сведения об активной камере и сплайне.
extern idCVar	g_showcamerainfo;
// [EN] g_showTestModelFrame: draw the test model frame and its skeleton.
// [RU] g_showTestModelFrame: рисовать кадр тестовой модели и её скелет.
extern idCVar	g_showTestModelFrame;
// [EN] g_showActiveEntities: highlight entities that are active.
// [RU] g_showActiveEntities: подсвечивать активные сущности.
extern idCVar	g_showActiveEntities;
// [EN] g_showEnemies: highlight enemy entities.
// [RU] g_showEnemies: подсвечивать вражеские сущности.
extern idCVar	g_showEnemies;

// [EN] g_frametime: print per-frame timing information.
// [RU] g_frametime: печатать тайминги каждого кадра.
extern idCVar	g_frametime;
// [EN] g_timeentities: print how much time each entity spends thinking.
// [RU] g_timeentities: печатать, сколько времени тратит каждая сущность на обработку.
extern idCVar	g_timeentities;

// [EN] ai_debugScript: debug output for AI scripting.
// [RU] ai_debugScript: отладочный вывод скриптов ИИ.
extern idCVar	ai_debugScript;
// [EN] ai_debugMove: draw AI movement and obstacle avoidance.
// [RU] ai_debugMove: рисовать движение ИИ и обход препятствий.
extern idCVar	ai_debugMove;
// [EN] ai_debugTrajectory: draw AI trajectory predictions.
// [RU] ai_debugTrajectory: рисовать предсказанные траектории ИИ.
extern idCVar	ai_debugTrajectory;
// [EN] ai_testPredictPath: test predicted AI paths.
// [RU] ai_testPredictPath: тестировать предсказание путей ИИ.
extern idCVar	ai_testPredictPath;
// [EN] ai_showCombatNodes: draw combat nodes used by monsters.
// [RU] ai_showCombatNodes: рисовать боевые узлы, используемые монстрами.
extern idCVar	ai_showCombatNodes;
// [EN] ai_showPaths: draw the paths the AI is following.
// [RU] ai_showPaths: рисовать пути, по которым идёт ИИ.
extern idCVar	ai_showPaths;
// [EN] ai_showObstacleAvoidance: draw obstacle avoidance steering.
// [RU] ai_showObstacleAvoidance: рисовать руление для обхода препятствий.
extern idCVar	ai_showObstacleAvoidance;
// [EN] ai_blockedFailSafe: enable the fail-safe for AI that gets stuck.
// [RU] ai_blockedFailSafe: включить защиту от «застревания» ИИ.
extern idCVar	ai_blockedFailSafe;

// [EN] g_dvTime: duration of the double-vision effect in seconds.
// [RU] g_dvTime: длительность эффекта двоения в секундах.
extern idCVar	g_dvTime;
// [EN] g_dvAmplitude: amplitude of the double-vision distortion.
// [RU] g_dvAmplitude: амплитуда искажения при двоении.
extern idCVar	g_dvAmplitude;
// [EN] g_dvFrequency: frequency of the double-vision distortion.
// [RU] g_dvFrequency: частота искажения при двоении.
extern idCVar	g_dvFrequency;

// [EN] g_kickTime: duration of the view kick in seconds.
// [RU] g_kickTime: длительность «пинка» камеры в секундах.
extern idCVar	g_kickTime;
// [EN] g_kickAmplitude: amplitude of the view kick.
// [RU] g_kickAmplitude: амплитуда «пинка» камеры.
extern idCVar	g_kickAmplitude;
// [EN] g_blobTime: duration of the screen blob effect in seconds.
// [RU] g_blobTime: длительность экранного эффекта «размытого пятна» в секундах.
extern idCVar	g_blobTime;
// [EN] g_blobSize: size of the screen blob effect.
// [RU] g_blobSize: размер экранного эффекта «размытого пятна».
extern idCVar	g_blobSize;

// [EN] g_testHealthVision: test the health-dependent vision effect.
// [RU] g_testHealthVision: тестировать эффект зрения, зависящий от здоровья.
extern idCVar	g_testHealthVision;
// [EN] g_editEntityMode: entity editing mode in the running game (drag entities).
// [RU] g_editEntityMode: режим редактирования сущностей прямо в игре (перетаскивание).
extern idCVar	g_editEntityMode;
// [EN] g_dragEntity: enable dragging entities with the mouse.
// [RU] g_dragEntity: включить перетаскивание сущностей мышью.
extern idCVar	g_dragEntity;
// [EN] g_dragDamping: damping applied to dragged entities.
// [RU] g_dragDamping: затухание движения перетаскиваемой сущности.
extern idCVar	g_dragDamping;
// [EN] g_dragShowSelection: highlight the entity being dragged.
// [RU] g_dragShowSelection: подсвечивать перетаскиваемую сущность.
extern idCVar	g_dragShowSelection;
// [EN] g_dropItemRotation: rotation applied to items dropped by the player.
// [RU] g_dropItemRotation: поворот предметов, выброшенных игроком.
extern idCVar	g_dropItemRotation;

// [EN] g_vehicleVelocity: vehicle velocity scale.
// [RU] g_vehicleVelocity: масштаб скорости транспорта.
extern idCVar	g_vehicleVelocity;
// [EN] g_vehicleForce: vehicle force scale.
// [RU] g_vehicleForce: масштаб силы транспорта.
extern idCVar	g_vehicleForce;
// [EN] g_vehicleSuspensionUp: suspension upward travel.
// [RU] g_vehicleSuspensionUp: ход подвески вверх.
extern idCVar	g_vehicleSuspensionUp;
// [EN] g_vehicleSuspensionDown: suspension downward travel.
// [RU] g_vehicleSuspensionDown: ход подвески вниз.
extern idCVar	g_vehicleSuspensionDown;
// [EN] g_vehicleSuspensionKCompress: suspension spring compression constant.
// [RU] g_vehicleSuspensionKCompress: коэффициент сжатия пружины подвески.
extern idCVar	g_vehicleSuspensionKCompress;
// [EN] g_vehicleSuspensionDamping: suspension damping constant.
// [RU] g_vehicleSuspensionDamping: коэффициент затухания подвески.
extern idCVar	g_vehicleSuspensionDamping;
// [EN] g_vehicleTireFriction: tire friction of vehicles.
// [RU] g_vehicleTireFriction: трение шин транспорта.
extern idCVar	g_vehicleTireFriction;

// [EN] ik_enable: enable inverse kinematics (IK) for legs and other limbs.
// [RU] ik_enable: включить инверсную кинематику (IK) для ног и других конечностей.
extern idCVar	ik_enable;
// [EN] ik_debug: draw IK joints and targets for debugging.
// [RU] ik_debug: рисовать суставы и цели IK для отладки.
extern idCVar	ik_debug;

// [EN] af_useLinearTime: use linear time stepping in the articulated-figure solver.
// [RU] af_useLinearTime: использовать линейный шаг времени в решателе сочленённых фигур.
extern idCVar	af_useLinearTime;
// [EN] af_useImpulseFriction: resolve friction with impulses (instead of force-based friction).
// [RU] af_useImpulseFriction: решать трение импульсами (вместо трения через силы).
extern idCVar	af_useImpulseFriction;
// [EN] af_useJointImpulseFriction: use impulse friction for joint constraints.
// [RU] af_useJointImpulseFriction: использовать импульсное трение для ограничений-суставов.
extern idCVar	af_useJointImpulseFriction;
// [EN] af_useSymmetry: exploit symmetric constraint matrices for speed.
// [RU] af_useSymmetry: использовать симметрию матриц ограничений для ускорения.
extern idCVar	af_useSymmetry;
// [EN] af_skipSelfCollision: skip collisions between bodies of the same articulated figure.
// [RU] af_skipSelfCollision: пропускать столкновения между телами одной сочленённой фигуры.
extern idCVar	af_skipSelfCollision;
// [EN] af_skipLimits: ignore joint limits (debug).
// [RU] af_skipLimits: игнорировать ограничения суставов (отладка).
extern idCVar	af_skipLimits;
// [EN] af_skipFriction: disable friction in the AF solver (debug).
// [RU] af_skipFriction: отключить трение в решателе AF (отладка).
extern idCVar	af_skipFriction;
// [EN] af_forceFriction: use a fixed friction value instead of computed friction.
// [RU] af_forceFriction: использовать фиксированное трение вместо вычисляемого.
extern idCVar	af_forceFriction;
// [EN] af_maxLinearVelocity: maximum linear velocity of AF bodies.
// [RU] af_maxLinearVelocity: максимальная линейная скорость тел AF.
extern idCVar	af_maxLinearVelocity;
// [EN] af_maxAngularVelocity: maximum angular velocity of AF bodies.
// [RU] af_maxAngularVelocity: максимальная угловая скорость тел AF.
extern idCVar	af_maxAngularVelocity;
// [EN] af_timeScale: time scale for the AF simulation (1 = real time).
// [RU] af_timeScale: масштаб времени симуляции AF (1 = реальное время).
extern idCVar	af_timeScale;
// [EN] af_jointFrictionScale: friction scale for joints.
// [RU] af_jointFrictionScale: масштаб трения суставов.
extern idCVar	af_jointFrictionScale;
// [EN] af_contactFrictionScale: friction scale for contacts.
// [RU] af_contactFrictionScale: масштаб трения контактов.
extern idCVar	af_contactFrictionScale;
// [EN] af_highlightBody: highlight the given body index.
// [RU] af_highlightBody: подсветить тело с заданным индексом.
extern idCVar	af_highlightBody;
// [EN] af_highlightConstraint: highlight the given constraint index.
// [RU] af_highlightConstraint: подсветить ограничение с заданным индексом.
extern idCVar	af_highlightConstraint;
// [EN] af_showTimings: print solver timings.
// [RU] af_showTimings: печатать тайминги решателя.
extern idCVar	af_showTimings;
// [EN] af_showConstraints: draw constraints.
// [RU] af_showConstraints: рисовать ограничения.
extern idCVar	af_showConstraints;
// [EN] af_showConstraintNames: print constraint names.
// [RU] af_showConstraintNames: печатать имена ограничений.
extern idCVar	af_showConstraintNames;
// [EN] af_showConstrainedBodies: draw bodies that are constrained together.
// [RU] af_showConstrainedBodies: рисовать тела, связанные ограничениями.
extern idCVar	af_showConstrainedBodies;
// [EN] af_showPrimaryOnly: show only primary constraints.
// [RU] af_showPrimaryOnly: показывать только первичные ограничения.
extern idCVar	af_showPrimaryOnly;
// [EN] af_showTrees: draw the body trees built by idAFTree.
// [RU] af_showTrees: рисовать деревья тел, построенные idAFTree.
extern idCVar	af_showTrees;
// [EN] af_showLimits: draw joint limits.
// [RU] af_showLimits: рисовать ограничения суставов.
extern idCVar	af_showLimits;
// [EN] af_showBodies: draw AF bodies.
// [RU] af_showBodies: рисовать тела AF.
extern idCVar	af_showBodies;
// [EN] af_showBodyNames: print AF body names.
// [RU] af_showBodyNames: печатать имена тел AF.
extern idCVar	af_showBodyNames;
// [EN] af_showMass: print the mass of each body.
// [RU] af_showMass: печатать массу каждого тела.
extern idCVar	af_showMass;
// [EN] af_showTotalMass: print the total mass of the figure.
// [RU] af_showTotalMass: печатать суммарную массу фигуры.
extern idCVar	af_showTotalMass;
// [EN] af_showInertia: print inertia tensors.
// [RU] af_showInertia: печатать тензоры инерции.
extern idCVar	af_showInertia;
// [EN] af_showVelocity: print linear and angular velocities.
// [RU] af_showVelocity: печатать линейные и угловые скорости.
extern idCVar	af_showVelocity;
// [EN] af_showActive: show only active bodies.
// [RU] af_showActive: показывать только активные тела.
extern idCVar	af_showActive;
// [EN] af_testSolid: test whether AF bodies start inside solid geometry.
// [RU] af_testSolid: проверять, не начинают ли тела AF внутри твёрдой геометрии.
extern idCVar	af_testSolid;

// [EN] rb_showTimings: print rigid-body solver timings.
// [RU] rb_showTimings: печатать тайминги решателя твёрдых тел.
extern idCVar	rb_showTimings;
// [EN] rb_showBodies: draw rigid bodies.
// [RU] rb_showBodies: рисовать твёрдые тела.
extern idCVar	rb_showBodies;
// [EN] rb_showMass: print rigid-body masses.
// [RU] rb_showMass: печатать массы твёрдых тел.
extern idCVar	rb_showMass;
// [EN] rb_showInertia: print rigid-body inertia tensors.
// [RU] rb_showInertia: печатать тензоры инерции твёрдых тел.
extern idCVar	rb_showInertia;
// [EN] rb_showVelocity: print rigid-body velocities.
// [RU] rb_showVelocity: печатать скорости твёрдых тел.
extern idCVar	rb_showVelocity;
// [EN] rb_showActive: show only active rigid bodies.
// [RU] rb_showActive: показывать только активные твёрдые тела.
extern idCVar	rb_showActive;

// [EN] pm_jumpheight: jump height of the player in game units.
// [RU] pm_jumpheight: высота прыжка игрока в игровых юнитах.
extern idCVar	pm_jumpheight;
// [EN] pm_stepsize: maximum step height the player can climb without jumping.
// [RU] pm_stepsize: максимальная высота ступеньки, на которую игрок заходит без прыжка.
extern idCVar	pm_stepsize;
// [EN] pm_crouchspeed: movement speed while crouching (units per second).
// [RU] pm_crouchspeed: скорость движения в приседе (юниты в секунду).
extern idCVar	pm_crouchspeed;
// [EN] pm_walkspeed: walking speed (units per second).
// [RU] pm_walkspeed: скорость ходьбы (юниты в секунду).
extern idCVar	pm_walkspeed;
// [EN] pm_runspeed: running speed (units per second).
// [RU] pm_runspeed: скорость бега (юниты в секунду).
extern idCVar	pm_runspeed;
// [EN] pm_noclipspeed: speed in noclip mode.
// [RU] pm_noclipspeed: скорость в режиме noclip.
extern idCVar	pm_noclipspeed;
// [EN] pm_spectatespeed: speed while spectating in multiplayer.
// [RU] pm_spectatespeed: скорость в режиме наблюдателя в сетевой игре.
extern idCVar	pm_spectatespeed;
// [EN] pm_spectatebbox: size of the spectator bounding box.
// [RU] pm_spectatebbox: размер ограничивающей рамки наблюдателя.
extern idCVar	pm_spectatebbox;
// [EN] pm_usecylinder: use a cylinder instead of a box for the player's collision model.
// [RU] pm_usecylinder: использовать цилиндр вместо коробки для модели столкновений игрока.
extern idCVar	pm_usecylinder;
// [EN] pm_minviewpitch: minimum view pitch in degrees (looking down limit).
// [RU] pm_minviewpitch: минимальный наклон взгляда в градусах (предел взгляда вниз).
extern idCVar	pm_minviewpitch;
// [EN] pm_maxviewpitch: maximum view pitch in degrees (looking up limit).
// [RU] pm_maxviewpitch: максимальный наклон взгляда в градусах (предел взгляда вверх).
extern idCVar	pm_maxviewpitch;
// [EN] pm_stamina: starting stamina of the player.
// [RU] pm_stamina: начальный запас выносливости игрока.
extern idCVar	pm_stamina;
// [EN] pm_staminathreshold: stamina below which running becomes impossible.
// [RU] pm_staminathreshold: порог выносливости, ниже которого бег невозможен.
extern idCVar	pm_staminathreshold;
// [EN] pm_staminarate: stamina drain per second while running.
// [RU] pm_staminarate: расход выносливости в секунду при беге.
extern idCVar	pm_staminarate;
// [EN] pm_crouchheight: height of the player's collision box when crouched.
// [RU] pm_crouchheight: высота коробки столкновений игрока в приседе.
extern idCVar	pm_crouchheight;
// [EN] pm_crouchviewheight: view height above the floor when crouched.
// [RU] pm_crouchviewheight: высота камеры над полом в приседе.
extern idCVar	pm_crouchviewheight;
// [EN] pm_normalheight: height of the player's collision box when standing.
// [RU] pm_normalheight: высота коробки столкновений игрока стоя.
extern idCVar	pm_normalheight;
// [EN] pm_normalviewheight: view height above the floor when standing.
// [RU] pm_normalviewheight: высота камеры над полом стоя.
extern idCVar	pm_normalviewheight;
// [EN] pm_deadheight: collision box height when the player is dead.
// [RU] pm_deadheight: высота коробки столкновений мёртвого игрока.
extern idCVar	pm_deadheight;
// [EN] pm_deadviewheight: view height when the player is dead.
// [RU] pm_deadviewheight: высота камеры, когда игрок мёртв.
extern idCVar	pm_deadviewheight;
// [EN] pm_crouchrate: how fast the player transitions between crouching and standing.
// [RU] pm_crouchrate: скорость перехода между приседом и стойкой.
extern idCVar	pm_crouchrate;
// [EN] pm_bboxwidth: width of the player's bounding box.
// [RU] pm_bboxwidth: ширина ограничивающей рамки игрока.
extern idCVar	pm_bboxwidth;
// [EN] pm_crouchbob: view bob while crouch-walking.
// [RU] pm_crouchbob: покачивание камеры при ходьбе в приседе.
extern idCVar	pm_crouchbob;
// [EN] pm_walkbob: view bob while walking.
// [RU] pm_walkbob: покачивание камеры при ходьбе.
extern idCVar	pm_walkbob;
// [EN] pm_runbob: view bob while running.
// [RU] pm_runbob: покачивание камеры при беге.
extern idCVar	pm_runbob;
// [EN] pm_runpitch: pitch component of the running bob.
// [RU] pm_runpitch: наклон (pitch) при беге.
extern idCVar	pm_runpitch;
// [EN] pm_runroll: roll component of the running bob.
// [RU] pm_runroll: крен (roll) при беге.
extern idCVar	pm_runroll;
// [EN] pm_bobup: vertical bob offset.
// [RU] pm_bobup: вертикальный сдвиг покачивания.
extern idCVar	pm_bobup;
// [EN] pm_bobpitch: pitch component of the generic bob.
// [RU] pm_bobpitch: наклон (pitch) общего покачивания.
extern idCVar	pm_bobpitch;
// [EN] pm_bobroll: roll component of the generic bob.
// [RU] pm_bobroll: крен (roll) общего покачивания.
extern idCVar	pm_bobroll;
// [EN] pm_thirdPersonRange: distance of the third-person camera from the player.
// [RU] pm_thirdPersonRange: расстояние камеры от игрока в третьем лице.
extern idCVar	pm_thirdPersonRange;
// [EN] pm_thirdPersonHeight: height of the third-person camera.
// [RU] pm_thirdPersonHeight: высота камеры в третьем лице.
extern idCVar	pm_thirdPersonHeight;
// [EN] pm_thirdPersonAngle: angle of the third-person camera around the player.
// [RU] pm_thirdPersonAngle: угол камеры вокруг игрока в третьем лице.
extern idCVar	pm_thirdPersonAngle;
// [EN] pm_thirdPersonClip: clip the third-person camera against the world.
// [RU] pm_thirdPersonClip: обрезать камеру третьего лица о геометрию мира.
extern idCVar	pm_thirdPersonClip;
// [EN] pm_thirdPerson: enable the third-person camera.
// [RU] pm_thirdPerson: включить камеру третьего лица.
extern idCVar	pm_thirdPerson;
// [EN] pm_thirdPersonDeath: use third-person camera on death.
// [RU] pm_thirdPersonDeath: использовать третье лицо при смерти.
extern idCVar	pm_thirdPersonDeath;
// [EN] pm_modelView: render the player's own model in the view (model view mode).
// [RU] pm_modelView: рисовать модель самого игрока в кадре (режим просмотра модели).
extern idCVar	pm_modelView;
// [EN] pm_airTics: number of tics the player can hold his breath under water.
// [RU] pm_airTics: число тиков, которое игрок может продержаться под водой.
extern idCVar	pm_airTics;

// [EN] g_showPlayerShadow: draw the player's shadow.
// [RU] g_showPlayerShadow: рисовать тень игрока.
extern idCVar	g_showPlayerShadow;
// [EN] g_showHud: show the heads-up display.
// [RU] g_showHud: показывать HUD (интерфейс на экране).
extern idCVar	g_showHud;
// [EN] g_showProjectilePct: print the projectile distance percentage.
// [RU] g_showProjectilePct: печатать процент пройденного снарядом пути.
extern idCVar	g_showProjectilePct;
// [EN] g_showBrass: show ejected shell casings.
// [RU] g_showBrass: показывать вылетающие гильзы.
extern idCVar	g_showBrass;
// [EN] g_gun_x: X offset of the first-person weapon model.
// [RU] g_gun_x: смещение модели оружия от первого лица по X.
extern idCVar	g_gun_x;
// [EN] g_gun_y: Y offset of the first-person weapon model.
// [RU] g_gun_y: смещение модели оружия от первого лица по Y.
extern idCVar	g_gun_y;
// [EN] g_gun_z: Z offset of the first-person weapon model.
// [RU] g_gun_z: смещение модели оружия от первого лица по Z.
extern idCVar	g_gun_z;
// [EN] g_viewNodalX: X position of the view nodal point (camera pivot).
// [RU] g_viewNodalX: положение узловой точки обзора (точки вращения камеры) по X.
extern idCVar	g_viewNodalX;
// [EN] g_viewNodalZ: Z position of the view nodal point.
// [RU] g_viewNodalZ: положение узловой точки обзора по Z.
extern idCVar	g_viewNodalZ;
// [EN] g_fov: field of view in degrees.
// [RU] g_fov: угол обзора в градусах.
extern idCVar	g_fov;
// [EN] g_testDeath: test death animations.
// [RU] g_testDeath: тестировать анимации смерти.
extern idCVar	g_testDeath;
// [EN] g_skipViewEffects: skip view effects (damage flash, double vision, etc.).
// [RU] g_skipViewEffects: пропускать экранные эффекты (вспышки урона, двоение и т. п.).
extern idCVar	g_skipViewEffects;
// [EN] g_mpWeaponAngleScale: angle scale of weapons in multiplayer.
// [RU] g_mpWeaponAngleScale: масштаб углов оружия в сетевой игре.
extern idCVar   g_mpWeaponAngleScale;

// [EN] g_testParticle: test particle type.
// [RU] g_testParticle: тип тестируемых частиц.
extern idCVar	g_testParticle;
// [EN] g_testParticleName: name of the particle system to test.
// [RU] g_testParticleName: имя тестируемой системы частиц.
extern idCVar	g_testParticleName;

// [EN] g_testPostProcess: name of the post-process effect to test.
// [RU] g_testPostProcess: имя тестируемого пост-эффекта.
extern idCVar	g_testPostProcess;

// [EN] g_testModelRotate: rotation speed of the test model.
// [RU] g_testModelRotate: скорость вращения тестовой модели.
extern idCVar	g_testModelRotate;
// [EN] g_testModelAnimate: animation to play on the test model.
// [RU] g_testModelAnimate: анимация тестовой модели.
extern idCVar	g_testModelAnimate;
// [EN] g_testModelBlend: blend factor between test-model animations.
// [RU] g_testModelBlend: коэффициент смешивания анимаций тестовой модели.
extern idCVar	g_testModelBlend;
// [EN] g_exportMask: mask used when exporting models.
// [RU] g_exportMask: маска, используемая при экспорте моделей.
extern idCVar	g_exportMask;
// [EN] g_flushSave: flush saved games to disk immediately (debug).
// [RU] g_flushSave: сразу сбрасывать сохранения на диск (отладка).
extern idCVar	g_flushSave;

// [EN] aas_test: run AAS tests.
// [RU] aas_test: запускать тесты AAS.
extern idCVar	aas_test;
// [EN] aas_showAreas: draw AAS areas.
// [RU] aas_showAreas: рисовать области AAS.
extern idCVar	aas_showAreas;
// [EN] aas_showPath: draw the AAS path of the player.
// [RU] aas_showPath: рисовать путь AAS игрока.
extern idCVar	aas_showPath;
// [EN] aas_showFlyPath: draw the AAS fly path.
// [RU] aas_showFlyPath: рисовать «летающий» путь AAS.
extern idCVar	aas_showFlyPath;
// [EN] aas_showWallEdges: draw AAS wall edges.
// [RU] aas_showWallEdges: рисовать рёбра стен AAS.
extern idCVar	aas_showWallEdges;
// [EN] aas_showHideArea: draw hiding areas.
// [RU] aas_showHideArea: рисовать области укрытия.
extern idCVar	aas_showHideArea;
// [EN] aas_pullPlayer: pull the player to the nearest AAS area (debug).
// [RU] aas_pullPlayer: притягивать игрока к ближайшей области AAS (отладка).
extern idCVar	aas_pullPlayer;
// [EN] aas_randomPullPlayer: pull the player to a random AAS area (debug).
// [RU] aas_randomPullPlayer: притягивать игрока к случайной области AAS (отладка).
extern idCVar	aas_randomPullPlayer;
// [EN] aas_goalArea: goal area for AAS path testing.
// [RU] aas_goalArea: целевая область для тестирования путей AAS.
extern idCVar	aas_goalArea;
// [EN] aas_showPushIntoArea: draw the direction used to push into an area.
// [RU] aas_showPushIntoArea: рисовать направление выталкивания в область.
extern idCVar	aas_showPushIntoArea;

// [EN] net_clientPredictGUI: predict GUI changes on the client (multiplayer).
// [RU] net_clientPredictGUI: предсказывать изменения GUI на клиенте (сетевая игра).
extern idCVar	net_clientPredictGUI;

// [EN] g_voteFlags: bit mask of vote options allowed on a server.
// [RU] g_voteFlags: битовая маска разрешённых на сервере вариантов голосования.
extern idCVar	g_voteFlags;
// [EN] g_mapCycle: name of the map cycle definition used by the server.
// [RU] g_mapCycle: имя объявления цикла карт, используемого сервером.
extern idCVar	g_mapCycle;
// [EN] g_balanceTDM: balance team deathmatch teams.
// [RU] g_balanceTDM: балансировать команды в командном deathmatch.
extern idCVar	g_balanceTDM;

// [EN] si_timeLimit: server time limit for a match in minutes.
// [RU] si_timeLimit: лимит времени матча на сервере в минутах.
extern idCVar	si_timeLimit;
// [EN] si_fragLimit: server frag limit for a match.
// [RU] si_fragLimit: лимит фрагов матча на сервере.
extern idCVar	si_fragLimit;
// [EN] si_gameType: game type of the server (DM, TDM, ...).
// [RU] si_gameType: тип игры сервера (DM, TDM, ...).
extern idCVar	si_gameType;
// [EN] si_map: map the server starts.
// [RU] si_map: карта, с которой стартует сервер.
extern idCVar	si_map;
// [EN] si_spectators: allow spectators on the server.
// [RU] si_spectators: разрешить наблюдателей на сервере.
extern idCVar	si_spectators;

// [EN] net_clientSelfSmoothing: smooth the local player's movement on the client.
// [RU] net_clientSelfSmoothing: сглаживать движение локального игрока на клиенте.
extern idCVar	net_clientSelfSmoothing;
// [EN] net_clientLagOMeter: show the lag-o-meter graph on the client.
// [RU] net_clientLagOMeter: показывать график задержки (lag-o-meter) на клиенте.
extern idCVar	net_clientLagOMeter;

// [EN] si_gameTypeArgs: string names of the si_gameType values, indexed by game type.
// [RU] si_gameTypeArgs: строковые имена значений si_gameType, индексированные типом игры.
extern const char *si_gameTypeArgs[];

// [EN] ui_skinArgs: string names of the skins selectable in the user interface.
// [RU] ui_skinArgs: строковые имена скинов, выбираемых в интерфейсе.
extern const char *ui_skinArgs[];

// [EN] End of the include guard started at line 29.
// [RU] Конец защиты от повторного включения, начатой в строке 29.
#endif /* !__SYS_CVAR_H__ */
