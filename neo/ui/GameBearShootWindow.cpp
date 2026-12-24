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
[EN] File overview (GameBearShootWindow.cpp): implementation of the BearShoot
     arcade mini-game shown inside a Doom 3 GUI window. It draws textured
     sprites (turret, turret base, bear, helicopter, goal/balloons, wind arrow,
     muzzle flash), simulates gravity, wind, collisions and shrinking/fade
     animation, tracks score/level/countdown, plays arcade UI sounds and saves
     all state into savegames. Everything in this file affects only this GUI
     mini-game; the main 3D game world, monsters and player stats are not
     changed (only UI sounds, GUI state strings and the arcade screen are).
[RU] Обзор файла (GameBearShootWindow.cpp): реализация аркадной мини-игры
     BearShoot внутри окна GUI Doom 3. Рисует спрайты с текстурами (турель,
     основание турели, медведь, вертолёт, мишень/шарики, стрелка ветра, вспышка
     выстрела), моделирует гравитацию, ветер, столкновения и анимацию
     сжатия/затухания, ведёт счёт/уровень/обратный отсчёт, проигрывает аркадные
     звуки UI и сохраняет всё состояние в сохранения игры. Всё в этом файле
     влияет только на эту мини-игру GUI; основной 3D-мир, монстры и параметры
     игрока не меняются (затрагиваются лишь звуки UI, строки состояния GUI и
     экран автомата).
=============================================================================
*/
// [EN] Engine precompiled header (types, idlib containers, declManager, common). / [RU] Предкомпилированный заголовок движка (типы, контейнеры idlib, declManager, common).
#include "../idlib/precompiled.h"
// [EN] MSVC precompiled-header marker: stop compiling the PCH at this point. / [RU] Маркер предкомпилированного заголовка MSVC: остановить включение PCH в этой точке.
#pragma hdrstop

// [EN] Session declarations: the global session object provides the sound world (session->sw) used below for direct arcade sound playback. / [RU] Объявления Session: глобальный объект session даёт звуковой мир (session->sw), через который ниже напрямую проигрываются аркадные звуки.
#include "../framework/Session_local.h"

// [EN] Device context (idDeviceContext): 2D drawing API used by BSEntity::Draw (rotated textured quad). / [RU] Контекст устройства (idDeviceContext): API 2D-отрисовки для BSEntity::Draw (повёрнутый прямоугольник с текстурой).
#include "DeviceContext.h"
// [EN] Base GUI window (idWindow): this mini-game window inherits its parsing, events, variables and savegame behavior. / [RU] Базовое окно GUI (idWindow): окно мини-игры наследует его разбор, события, переменные и сохранение.
#include "Window.h"
// [EN] Local user interface (idUserInterfaceLocal): provides cursor position, GUI time, state strings and named events for the mini-game. / [RU] Локальный интерфейс (idUserInterfaceLocal): даёт позицию курсора, время GUI, строки состояния и именованные события для мини-игры.
#include "UserInterfaceLocal.h"
// [EN] Own header: declares BSEntity and idGameBearShootWindow (must come after the base-window headers). / [RU] Собственный заголовок: объявляет BSEntity и idGameBearShootWindow (идёт после заголовков базового окна).
#include "GameBearShootWindow.h"


// [EN] BEAR_GRAVITY: downward acceleration of the flying bear in GUI pixels per second squared; added to velocity.y each step (positive y points down on screen). / [RU] BEAR_GRAVITY: ускорение медведя вниз в пикселях GUI в секунду в квадрате; каждый шаг прибавляется к velocity.y (положительный y направлен вниз по экрану).
#define BEAR_GRAVITY 240
// [EN] BEAR_SIZE: initial/display width and height of the bear sprite in GUI units (also multiplied by the shrink fraction after a hit or miss). / [RU] BEAR_SIZE: начальная/отображаемая ширина и высота спрайта медведя в единицах GUI (также умножается на долю сжатия после попадания или промаха).
#define BEAR_SIZE 24.f
// [EN] BEAR_SHRINK_TIME: shrink duration in milliseconds after the bear hits the helicopter (2000 ms); a miss on the ground/offscreen uses a hard-coded 750 ms instead. / [RU] BEAR_SHRINK_TIME: длительность сжатия в миллисекундах после попадания медведя в вертолёт (2000 мс); при промахе (земля/край экрана) используется жёстко заданное значение 750 мс.
#define BEAR_SHRINK_TIME 2000.f

// [EN] MAX_WINDFORCE: reference maximum horizontal wind acceleration/strength (100); random wind gets 75% base plus 25% added to the chosen direction, and the wind arrow width is scaled by force/100. / [RU] MAX_WINDFORCE: эталонная максимальная сила/ускорение ветра по горизонтали (100); случайный ветер получает 75% базы плюс 25% в выбранном направлении, а ширина стрелки ветра масштабируется как сила/100.
#define MAX_WINDFORCE 100.f

// [EN] Global console variable bearTurretAngle (float, default 0): current turret aim angle in degrees, set by the GUI script (mouse aiming) and copied into turretAngle/turret rotation in UpdateGame; reset to 0 on New Game; not stored in savegames. / [RU] Глобальная консольная переменная bearTurretAngle (float, по умолчанию 0): текущий угол прицеливания турели в градусах; задаётся скриптом GUI (наведение мышью) и копируется в turretAngle/поворот турели в UpdateGame; сбрасывается в 0 при New Game; в сохранения не пишется.
idCVar bearTurretAngle( "bearTurretAngle", "0", CVAR_FLOAT, "" );
// [EN] Global console variable bearTurretForce (float, default 200): initial launch speed of the bear when the Fire button is pressed; read in UpdateButtons on each shot; reset to 200 on New Game; not stored in savegames. / [RU] Глобальная консольная переменная bearTurretForce (float, по умолчанию 200): начальная скорость запуска медведя при нажатии Fire; читается в UpdateButtons при каждом выстреле; сбрасывается в 200 при New Game; в сохранения не пишется.
idCVar bearTurretForce( "bearTurretForce", "200", CVAR_FLOAT, "" );

/*
*****************************************************************************
* BSEntity
****************************************************************************
*/
/*
====================
[EN] BSEntity::BSEntity: constructs one sprite/quad of the mini-game, stores the
     owning window and initializes default visual/motion state: visible, white
     opaque color, empty material name and NULL material pointer, 8x8 size, no
     rotation/spin, no fades, position and velocity at the origin. Affects only
     the arcade screen until CommonInit/SetMaterial change the sprite.
[RU] BSEntity::BSEntity: создаёт один спрайт/квад мини-игры, запоминает окно-
     владельца и задаёт начальное состояние: видим, белый непрозрачный цвет,
     пустое имя материала и NULL-указатель, размер 8x8, без вращения/спина, без
     затухания, позиция и скорость в нуле. Влияет только на экран автомата,
     пока CommonInit/SetMaterial не изменят спрайт.
@param _game [EN] Owning BearShoot window (stored for savegame string helpers; not owned/deleted here) / [RU] Окно BearShoot-владелец (хранится для строковых помощников сохранения; здесь не удаляется)
====================
*/
BSEntity::BSEntity(idGameBearShootWindow* _game) {
	// [EN] Remember the owning mini-game window (used in WriteToSaveGame/ReadFromSaveGame for string helpers). / [RU] Запомнить окно-владельца мини-игры (используется в сохранении для строковых помощников).
	game = _game;
	// [EN] Start visible; hidden sprites (bear before firing, gunblast) are skipped by Update/Draw. / [RU] Изначально видим; скрытые спрайты (медведь до выстрела, вспышка) пропускаются в Update/Draw.
	visible = true;

	// [EN] White opaque RGBA color (1,1,1,1); alpha is later animated by fadeIn/fadeOut. / [RU] Белый непрозрачный цвет RGBA (1,1,1,1); альфа позже анимируется через fadeIn/fadeOut.
	entColor = colorWhite;
	// [EN] No material name yet; SetMaterial fills it and used for saving/restoring the sprite texture. / [RU] Имя материала пока пустое; SetMaterial заполняет его, и оно используется для сохранения/восстановления текстуры спрайта.
	materialName = "";
	// [EN] Material pointer is NULL until SetMaterial resolves a name via declManager; it is owned by the material system. / [RU] Указатель материала равен NULL до вызова SetMaterial; сам материал принадлежит системе материалов.
	material = NULL;
	// [EN] Default 8x8 GUI-unit quad; CommonInit or UpdateBear later calls SetSize with the real size. / [RU] Размер по умолчанию 8x8 единиц GUI; CommonInit или UpdateBear позже задают реальный размер через SetSize.
	width = height = 8;
	// [EN] Rotation angle in degrees (0 = unrotated); Update adds rotationSpeed and game logic sets it directly for turret/bear/wind. / [RU] Угол поворота в градусах (0 = без поворота); Update прибавляет rotationSpeed, а логика игры задаёт его напрямую для турели/медведя/ветра.
	rotation = 0.f;
	// [EN] Angular speed in degrees per second (stays 0 in this mini-game; Update adds it to rotation each step). / [RU] Угловая скорость в градусах в секунду (в этой мини-игре остаётся 0; Update прибавляет её к rotation каждый шаг).
	rotationSpeed = 0.f;
	// [EN] Fade-in disabled by default; when true, Update raises alpha toward 1 at 1.0 per second. / [RU] Появление отключено по умолчанию; при true Update поднимает альфу к 1 со скоростью 1.0 в секунду.
	fadeIn = false;
	// [EN] Fade-out disabled by default; when true, Update lowers alpha toward 0 at 1.0 per second. / [RU] Исчезновение отключено по умолчанию; при true Update опускает альфу к 0 со скоростью 1.0 в секунду.
	fadeOut = false;

	// [EN] Start at GUI position (0,0); CommonInit/UpdateGame place sprites at their screen positions. / [RU] Начальная позиция в GUI (0,0); CommonInit/UpdateGame расставляют спрайты по экранным позициям.
	position.Zero();
	// [EN] Start with zero velocity (no motion until fired, dropped or pushed by the game). / [RU] Нулевая начальная скорость (спрайт неподвижен, пока его не запустят, не уронят или не подтолкнут логикой игры).
	velocity.Zero();
}

// [EN] BSEntity destructor: intentionally empty - the sprite owns no heap memory; the material pointer belongs to declManager and the window pointer is not owned. / [RU] Деструктор BSEntity: намеренно пустой — у спрайта нет собственной памяти в куче; материал принадлежит declManager, окно не является его владением.
BSEntity::~BSEntity() {
}

/*
======================
BSEntity::WriteToSaveGame
======================
*/
/*
====================
[EN] BSEntity::WriteToSaveGame: serializes this sprite's state into the current
     savegame stream: material name (via the owning window's length-prefixed
     string helper), width, height, visibility, RGBA tint, position, rotation,
     rotationSpeed, velocity and fade flags. The material pointer and owning
     window pointer are not written; they are rebuilt when loading. Required so
     the arcade screen resumes correctly after loading a saved game.
[RU] BSEntity::WriteToSaveGame: записывает состояние спрайта в поток
     сохранения: имя материала (через строковый помощник окна с префиксом
     длины), ширину, высоту, видимость, цвет RGBA, позицию, поворот,
     rotationSpeed, скорость и флаги затухания. Указатели материала и окна не
     пишутся — они восстанавливаются при загрузке. Нужно, чтобы экран автомата
     корректно продолжил работу после загрузки сохранения.
@param savefile [EN] Savegame file open for writing / [RU] Файл сохранения, открытый для записи
====================
*/
void BSEntity::WriteToSaveGame( idFile *savefile ) {

	// [EN] Write material name as length-prefixed string through the owning window; ReadFromSaveGame will re-resolve the material pointer from it. / [RU] Записать имя материала строкой с префиксом длины через окно-владельца; ReadFromSaveGame затем восстановит по нему указатель материала.
	game->WriteSaveGameString( materialName, savefile );

	// [EN] Save sprite width in GUI units (+ the hit box and drawn size use it). / [RU] Сохранить ширину спрайта в единицах GUI (используется для отрисовки и области попадания).
	savefile->Write( &width, sizeof(width) );
	// [EN] Save sprite height in GUI units. / [RU] Сохранить высоту спрайта в единицах GUI.
	savefile->Write( &height, sizeof(height) );
	// [EN] Save visibility flag (false for hidden bear/gunblast). / [RU] Сохранить флаг видимости (false для скрытых медведя/вспышки).
	savefile->Write( &visible, sizeof(visible) );

	// [EN] Save RGBA tint including alpha (fade state). / [RU] Сохранить цвет RGBA вместе с альфой (состояние затухания).
	savefile->Write( &entColor, sizeof(entColor) );
	// [EN] Save screen-space position (x,y) in GUI units. / [RU] Сохранить позицию (x,y) в единицах GUI.
	savefile->Write( &position, sizeof(position) );
	// [EN] Save rotation angle in degrees. / [RU] Сохранить угол поворота в градусах.
	savefile->Write( &rotation, sizeof(rotation) );
	// [EN] Save angular speed in degrees per second. / [RU] Сохранить угловую скорость в градусах в секунду.
	savefile->Write( &rotationSpeed, sizeof(rotationSpeed) );
	// [EN] Save velocity (x,y) in GUI units per second (gravity/wind/launch motion). / [RU] Сохранить скорость (x,y) в единицах GUI в секунду (движение от гравитации/ветра/выстрела).
	savefile->Write( &velocity, sizeof(velocity) );

	// [EN] Save fade-in flag (alpha rising). / [RU] Сохранить флаг появления (рост альфы).
	savefile->Write( &fadeIn, sizeof(fadeIn) );
	// [EN] Save fade-out flag (alpha falling). / [RU] Сохранить флаг исчезновения (падение альфы).
	savefile->Write( &fadeOut, sizeof(fadeOut) );
}

/*
======================
BSEntity::ReadFromSaveGame
======================
*/
/*
====================
[EN] BSEntity::ReadFromSaveGame: restores the sprite from a savegame in the same
     order as WriteToSaveGame: reconnects the owning window, reads the material
     name and resolves it again via SetMaterial (so the pointer is valid after
     load), then restores width, height, visibility, RGBA color, position,
     rotation, rotationSpeed, velocity and fade flags. Affects only the restored
     arcade sprites; base idWindow data was already read by the window.
[RU] BSEntity::ReadFromSaveGame: восстанавливает спрайт из сохранения в том же
     порядке, что и запись: заново привязывает окно-владельца, читает имя
     материала и находит его через SetMaterial (чтобы указатель стал валидным
     после загрузки), затем восстанавливает ширину, высоту, видимость, цвет
     RGBA, позицию, поворот, rotationSpeed, скорость и флаги затухания. Влияет
     только на восстановленные спрайты автомата; базовые данные idWindow уже
     прочитаны самим окном.
@param savefile [EN] Savegame file open for reading / [RU] Файл сохранения, открытый для чтения
@param _game [EN] Owning BearShoot window to attach to / [RU] Окно BearShoot-владелец, к которому привязать спрайт
====================
*/
void BSEntity::ReadFromSaveGame( idFile *savefile, idGameBearShootWindow* _game ) {
	// [EN] Attach the restored sprite to the owning window passed by the loader. / [RU] Привязать восстановленный спрайт к окну-владельцу, переданному загрузчиком.
	game = _game;

	// [EN] Read the saved material name (length-prefixed string). / [RU] Прочитать сохранённое имя материала (строка с префиксом длины).
	game->ReadSaveGameString( materialName, savefile );
	// [EN] Re-resolve materialName into a valid material pointer and mark it GUI-sorted for drawing. / [RU] Заново найти материал по materialName и пометить его GUI-сортировкой для отрисовки.
	SetMaterial( materialName );

	// [EN] Restore width in GUI units. / [RU] Восстановить ширину в единицах GUI.
	savefile->Read( &width, sizeof(width) );
	// [EN] Restore height in GUI units. / [RU] Восстановить высоту в единицах GUI.
	savefile->Read( &height, sizeof(height) );
	// [EN] Restore visibility flag. / [RU] Восстановить флаг видимости.
	savefile->Read( &visible, sizeof(visible) );

	// [EN] Restore RGBA tint/alpha. / [RU] Восстановить цвет RGBA/альфу.
	savefile->Read( &entColor, sizeof(entColor) );
	// [EN] Restore screen-space position. / [RU] Восстановить позицию на экране.
	savefile->Read( &position, sizeof(position) );
	// [EN] Restore rotation angle in degrees. / [RU] Восстановить угол поворота в градусах.
	savefile->Read( &rotation, sizeof(rotation) );
	// [EN] Restore angular speed. / [RU] Восстановить угловую скорость.
	savefile->Read( &rotationSpeed, sizeof(rotationSpeed) );
	// [EN] Restore velocity vector. / [RU] Восстановить вектор скорости.
	savefile->Read( &velocity, sizeof(velocity) );

	// [EN] Restore fade-in flag. / [RU] Восстановить флаг появления.
	savefile->Read( &fadeIn, sizeof(fadeIn) );
	// [EN] Restore fade-out flag. / [RU] Восстановить флаг исчезновения.
	savefile->Read( &fadeOut, sizeof(fadeOut) );
}

/*
======================
BSEntity::SetMaterial
======================
*/
/*
====================
[EN] BSEntity::SetMaterial: changes the sprite's texture by material name. It
     stores materialName (for savegames), looks up the idMaterial through the
     global declaration manager and sets its sort mode to SS_GUI so the GUI
     sprite draws on top of the game view. Affects what the player sees on the
     arcade screen (turret/bear/helicopter/goal/wind/gunblast textures).
[RU] BSEntity::SetMaterial: меняет текстуру спрайта по имени материала. Сохраняет
     materialName (для сохранений), находит idMaterial через глобальный менеджер
     деклараций и ставит сортировку SS_GUI, чтобы спрайт GUI рисовался поверх
     игрового вида. Влияет на картинку на экране автомата (текстуры турели,
     медведя, вертолёта, мишени, ветра, вспышки).
@param name [EN] Material declaration name (e.g. "game/bearshoot/bear") / [RU] Имя материала-декларации (например, "game/bearshoot/bear")
====================
*/
void BSEntity::SetMaterial(const char* name) {
	// [EN] Remember the material name for saving and later re-resolution. / [RU] Запомнить имя материала для сохранения и повторного поиска.
	materialName = name;
	// [EN] Resolve the material declaration by name via declManager (pointer owned by engine). / [RU] Найти декларацию материала по имени через declManager (указатель принадлежит движку).
	material = declManager->FindMaterial( name );
	// [EN] Draw this material in the GUI pass (SS_GUI) above the 3D scene; no NULL check in original code. / [RU] Рисовать материал в проходе GUI (SS_GUI) поверх 3D-сцены; проверки на NULL в оригинале нет.
	material->SetSort( SS_GUI );
}

/*
======================
BSEntity::SetSize
======================
*/
/*
====================
[EN] BSEntity::SetSize: sets the sprite's drawn width and height in GUI units.
     Besides visuals, these values define the bear/helicopter collision box
     (bear center and helicopter width/height are used in UpdateBear) and the
     bear shrinking animation updates them every frame. Only the mini-game
     screen and hit detection are affected.
[RU] BSEntity::SetSize: задаёт ширину и высоту отрисовки спрайта в единицах
     GUI. Кроме картинки, эти значения задают область столкновения медведя и
     вертолёта (центр медведя и размеры вертолёта используются в UpdateBear), а
     анимация сжатия медведя обновляет их каждый кадр. Затрагиваются только
     экран мини-игры и проверка попаданий.
@param _width [EN] New width in GUI units / [RU] Новая ширина в единицах GUI
@param _height [EN] New height in GUI units / [RU] Новая высота в единицах GUI
====================
*/
void BSEntity::SetSize( float _width, float _height ) {
	// [EN] Store new width (also affects drawing and collision bounds). / [RU] Сохранить новую ширину (влияет на отрисовку и границы столкновения).
	width = _width;
	// [EN] Store new height. / [RU] Сохранить новую высоту.
	height = _height;
}

/*
======================
BSEntity::SetVisible
======================
*/
/*
====================
[EN] BSEntity::SetVisible: shows or hides the sprite. Hidden sprites return
     early from Update (no motion/fades) and are skipped by Draw, so the player
     stops seeing them (e.g. bear waiting to fire or gunblast hidden after fade).
     Only the mini-game display/updates are affected.
[RU] BSEntity::SetVisible: показывает или скрывает спрайт. Скрытые спрайты
     сразу выходят из Update (без движения/затухания) и пропускаются в Draw,
     поэтому игрок их не видит (например, медведь до выстрела или вспышка после
     исчезновения). Затрагиваются только отображение и обновление мини-игры.
@param isVisible [EN] true = update and draw, false = hidden / [RU] true = обновлять и рисовать, false = скрыть
====================
*/
void BSEntity::SetVisible( bool isVisible ) {
	// [EN] Apply visibility; used for hiding the bear after a hit and showing/hiding gunblast/helicopter. / [RU] Применить видимость; используется для скрытия медведя после попадания и показа/скрытия вспышки/вертолёта.
	visible = isVisible;
}

/*
======================
BSEntity::Update
======================
*/
/*
====================
[EN] BSEntity::Update: advances one sprite by a fixed timeslice. Hidden sprites
     do nothing. Visible sprites fade in (alpha +1/s until 1) or fade out
     (alpha -1/s until 0), clear the corresponding fade flag when finished,
     integrate position += velocity * timeslice and rotation += rotationSpeed *
     timeslice. Called for every entity from UpdateGame; affects only mini-game
     animation/motion, not the 3D world.
[RU] BSEntity::Update: продвигает один спрайт на заданный шаг времени. Скрытые
     спрайты ничего не делают. Видимые спрайты появляются (альфа +1/с до 1) или
     исчезают (альфа -1/с до 0), по завершении сбрасывают соответствующий флаг,
     затем позиция += скорость * шаг и поворот += rotationSpeed * шаг.
     Вызывается для всех сущностей из UpdateGame; влияет только на анимацию и
     движение мини-игры, не на 3D-мир.
@param timeslice [EN] Fixed time step in seconds (timeSlice = 0.016 from UpdateGame) / [RU] Фиксированный шаг времени в секундах (timeSlice = 0.016 из UpdateGame)
====================
*/
void BSEntity::Update( float timeslice ) {

	// [EN] Hidden sprite: skip all fades and motion. / [RU] Скрытый спрайт: пропустить всё затухание и движение.
	if ( !visible ) {
		// [EN] Leave Update without changing the sprite. / [RU] Выйти из Update, не меняя спрайт.
		return;
	}

	// Fades
	// [EN] Existing comment "Fades" above: fade-in raises alpha toward 1 while fadeIn flag is set. / [RU] Существующий комментарий «Fades» выше: появление поднимает альфу к 1, пока установлен fadeIn.
	if ( fadeIn && entColor.w < 1.f ) {
		// [EN] Increase alpha by 1.0 per second * timeslice (about 1 second from 0 to 1). / [RU] Увеличить альфу на 1.0 в секунду * timeslice (примерно 1 секунда от 0 до 1).
		entColor.w += 1 * timeslice;
		// [EN] Reached full opacity? / [RU] Достигли полной непрозрачности?
		if ( entColor.w >= 1.f ) {
			// [EN] Clamp alpha exactly to 1.0. / [RU] Ограничить альфу ровно единицей.
			entColor.w = 1.f;
			// [EN] Fade-in finished; stop animating alpha. / [RU] Появление завершено; остановить анимацию альфы.
			fadeIn = false;
		}
	}
	// [EN] Fade-out lowers alpha toward 0 while fadeOut flag is set. / [RU] Исчезновение опускает альфу к 0, пока установлен fadeOut.
	if ( fadeOut && entColor.w > 0.f ) {
		// [EN] Decrease alpha by 1.0 per second * timeslice. / [RU] Уменьшить альфу на 1.0 в секунду * timeslice.
		entColor.w -= 1 * timeslice;
		// [EN] Reached full transparency? / [RU] Достигли полной прозрачности?
		if ( entColor.w <= 0.f ) {
			// [EN] Clamp alpha exactly to 0.0. / [RU] Ограничить альфу ровно нулём.
			entColor.w = 0.f;
			// [EN] Fade-out finished; stop animating alpha. / [RU] Исчезновение завершено; остановить анимацию альфы.
			fadeOut = false;
		}
	}

	// Move the entity
	// [EN] Existing comment "Move the entity" above: simple Euler integration - move sprite by velocity * timeslice. / [RU] Существующий комментарий «Move the entity» выше: простое интегрирование Эйлера — сдвинуть спрайт на скорость * шаг.
	position += velocity * timeslice;

	// Rotate Entity
	// [EN] Existing comment "Rotate Entity" above: add angular speed * timeslice to the angle (turret/bear/wind set rotation directly elsewhere). / [RU] Существующий комментарий «Rotate Entity» выше: прибавить угловую скорость * шаг к углу (турель/медведь/ветер задают rotation напрямую в другом месте).
	rotation += rotationSpeed * timeslice;
}

/*
======================
BSEntity::Draw
======================
*/
/*
====================
[EN] BSEntity::Draw: if the sprite is visible, draws its material as a rotated
     textured quad at the sprite position with its current width/height, RGBA
     tint and rotation in radians (degrees converted with DEG2RAD). Scale 1.0,
     1.0 keeps texture coordinates unchanged. This is the actual picture of the
     mini-game sprites on screen; hidden sprites are not drawn.
[RU] BSEntity::Draw: если спрайт видим, рисует его материал как повёрнутый
     прямоугольник с текстурой в позиции спрайта с текущими шириной/высотой,
     цветом RGBA и поворотом в радианах (градусы через DEG2RAD). Масштаб 1.0,
     1.0 оставляет координаты текстуры без изменений. Это и есть картинка
     спрайтов мини-игры на экране; скрытые спрайты не рисуются.
@param dc [EN] Device context for 2D GUI drawing / [RU] Контекст устройства для 2D-отрисовки GUI
====================
*/
void BSEntity::Draw(idDeviceContext *dc) {
	// [EN] Draw only visible sprites. / [RU] Рисовать только видимые спрайты.
	if ( visible ) {
		// [EN] Draw textured quad at (position.x, position.y), size width x height, material, RGBA entColor, texture scale 1.0/1.0, rotation converted from degrees to radians. / [RU] Нарисовать текстурированный прямоугольник в (position.x, position.y), размер width x height, материал, цвет entColor, масштаб текстуры 1.0/1.0, поворот из градусов в радианы.
		dc->DrawMaterialRotated( position.x, position.y, width, height, material, entColor, 1.0f, 1.0f, DEG2RAD(rotation) );
	}
}

/*
*****************************************************************************
* idGameBearShootWindow
****************************************************************************
*/
/*
====================
[EN] idGameBearShootWindow::idGameBearShootWindow(d, g): constructor used by
     the window factory when a .gui file creates the mini-game. Passes the
     device context and local GUI to idWindow, stores dc/gui in the window's
     own fields and calls CommonInit to reset the game and build all sprites,
     precaching its sounds/materials. Affects only this GUI arcade window.
[RU] idGameBearShootWindow::idGameBearShootWindow(d, g): конструктор, который
     фабрика окон вызывает при создании мини-игры из .gui-файла. Передаёт
     контекст устройства и локальный GUI в idWindow, сохраняет dc/gui в полях
     окна и вызывает CommonInit для сброса игры и создания всех спрайтов с
     предзагрузкой звуков/материалов. Влияет только на это окно аркады GUI.
@param d [EN] Device context for 2D drawing / [RU] Контекст устройства для 2D-отрисовки
@param g [EN] Owning local user interface / [RU] Локальный интерфейс-владелец
====================
*/
idGameBearShootWindow::idGameBearShootWindow(idDeviceContext *d, idUserInterfaceLocal *g) : idWindow(d, g) {
	// [EN] Cache the device context pointer used by Draw to render all BSEntity sprites. / [RU] Сохранить указатель контекста устройства, через который Draw рисует спрайты BSEntity.
	dc = d;
	// [EN] Cache the local GUI pointer (cursor, time, named events, state strings). / [RU] Сохранить указатель локального GUI (курсор, время, именованные события, строки состояния).
	gui = g;
	// [EN] Perform common setup: precache sounds/materials, reset state, create sprites. / [RU] Выполнить общую настройку: предзагрузка звуков/материалов, сброс состояния, создание спрайтов.
	CommonInit();
}

/*
====================
[EN] idGameBearShootWindow::idGameBearShootWindow(g): GUI-only constructor.
     Passes gui to idWindow (whose one-argument constructor sets dc = NULL),
     stores gui again and runs CommonInit. In the original engine the active
     window factory uses the (dc, gui) constructor; this overload exists for
     construction without an explicit drawing context. Affects only the arcade
     window initialization.
[RU] idGameBearShootWindow::idGameBearShootWindow(g): конструктор только с GUI.
     Передаёт gui в idWindow (его конструктор с одним аргументом ставит
     dc = NULL), снова сохраняет gui и вызывает CommonInit. В оригинальном
     движке фабрика окон использует конструктор (dc, gui); эта перегрузка
     нужна для создания без явного контекста отрисовки. Влияет только на
     инициализацию окна аркады.
@param g [EN] Owning local user interface / [RU] Локальный интерфейс-владелец
====================
*/
idGameBearShootWindow::idGameBearShootWindow(idUserInterfaceLocal *g) : idWindow(g) {
	// [EN] Store the local GUI pointer (base idWindow already received it and initialized its defaults). / [RU] Сохранить указатель локального GUI (базовый idWindow уже получил его и инициализировал свои поля).
	gui = g;
	// [EN] Perform common initialization (sounds, materials, state, sprite list). / [RU] Выполнить общую инициализацию (звуки, материалы, состояние, список спрайтов).
	CommonInit();
}

/*
====================
[EN] ~idGameBearShootWindow: destroys the window and deletes every owned
     BSEntity sprite in the entities list (DeleteContents(true) destroys each
     pointed object and clears the list). Called when the GUI/menu containing
     the arcade machine is torn down; affects only GUI memory cleanup.
[RU] ~idGameBearShootWindow: уничтожает окно и удаляет все принадлежащие ему
     спрайты BSEntity из списка entities (DeleteContents(true) уничтожает
     каждый объект по указателю и очищает список). Вызывается при уничтожении
     GUI/меню с автоматом; влияет только на освобождение памяти GUI.
====================
*/
idGameBearShootWindow::~idGameBearShootWindow() {
	// [EN] Free all BSEntity objects owned by the list (and forget their pointers). / [RU] Освободить все принадлежащие списку объекты BSEntity (указатели после этого недействительны).
	entities.DeleteContents(true);
}

/*
=============================
idGameBearShootWindow::WriteToSaveGame
=============================
*/
/*
====================
[EN] idGameBearShootWindow::WriteToSaveGame: saves the complete arcade state.
     First asks idWindow to save base window fields, then serializes the four
     idWinBool control flags (gamerunning, onFire, onContinue, onNewGame),
     timer/game-over state, current level/score/pending flags, bear shrink
     state, turret angle/force, wind force/update time, the number of BSEntity
     sprites and every sprite's own state, and finally the entity-list indices
     of turret, bear, helicopter, goal, wind and gunblast so the raw pointers
     can be reconnected after loading. Global cvars (bearTurretAngle/
     bearTurretForce) are NOT saved by this function.
[RU] idGameBearShootWindow::WriteToSaveGame: сохраняет полное состояние аркады.
     Сначала просит idWindow сохранить базовые поля окна, затем записывает
     четыре управляющих idWinBool (gamerunning, onFire, onContinue, onNewGame),
     состояние таймера/конца игры, текущий уровень/счёт/отложенные флаги,
     состояние сжатия медведя, угол/силу турели, силу/время обновления ветра,
     число спрайтов BSEntity и состояние каждого спрайта, а в конце — индексы
     в списке entities для turret, bear, helicopter, goal, wind и gunblast,
     чтобы после загрузки восстановить сырые указатели. Глобальные cvar
     (bearTurretAngle/bearTurretForce) эта функция НЕ сохраняет.
@param savefile [EN] Savegame file open for writing / [RU] Файл сохранения, открытый для записи
====================
*/
void idGameBearShootWindow::WriteToSaveGame( idFile *savefile ) {
	// [EN] Save base idWindow state first (window rectangles, appearance, common winvars, children). / [RU] Сначала сохранить базовое состояние idWindow (прямоугольники, внешний вид, общие winvars, дочерние окна).
	idWindow::WriteToSaveGame( savefile );

	// [EN] Save control flag gamerunning (true while the mini-game loop is active). / [RU] Сохранить флаг управления gamerunning (true, пока активен игровой цикл мини-игры).
	gamerunning.WriteToSaveGame( savefile );
	// [EN] Save onFire trigger flag (set by the Fire button, consumed in UpdateButtons). / [RU] Сохранить флаг-триггер onFire (ставится кнопкой Fire, обрабатывается в UpdateButtons).
	onFire.WriteToSaveGame( savefile );
	// [EN] Save onContinue flag (Continue after Game Over). / [RU] Сохранить флаг onContinue (продолжение после Game Over).
	onContinue.WriteToSaveGame( savefile );
	// [EN] Save onNewGame flag (starts/reset a fresh game). / [RU] Сохранить флаг onNewGame (запуск/сброс новой игры).
	onNewGame.WriteToSaveGame( savefile );

	// [EN] Save fixed simulation step in seconds (normally 0.016). / [RU] Сохранить фиксированный шаг симуляции в секундах (обычно 0.016).
	savefile->Write( &timeSlice, sizeof(timeSlice) );
	// [EN] Save remaining countdown time in seconds. / [RU] Сохранить оставшееся время обратного отсчёта в секундах.
	savefile->Write( &timeRemaining, sizeof(timeRemaining) );
	// [EN] Save game-over flag (blocks scoring and fires GameOver once). / [RU] Сохранить флаг конца игры (блокирует счёт и один раз вызывает GameOver).
	savefile->Write( &gameOver, sizeof(gameOver) );

	// [EN] Save current difficulty level (1 + one per 5 hits). / [RU] Сохранить текущий уровень сложности (1 + один за каждые 5 попаданий).
	savefile->Write( &currentLevel, sizeof(currentLevel) );
	// [EN] Save hits/score count shown as player_score. / [RU] Сохранить число попаданий/счёт, показываемый как player_score.
	savefile->Write( &goalsHit, sizeof(goalsHit) );
	// [EN] Save pending score-update flag (processed by UpdateScore on the next update). / [RU] Сохранить флаг отложенного обновления счёта (обрабатывается в UpdateScore на следующем обновлении).
	savefile->Write( &updateScore, sizeof(updateScore) );
	// [EN] Save bearHitTarget flag (true after the bear hit the helicopter until the next shot). / [RU] Сохранить флаг bearHitTarget (true после попадания медведя в вертолёт до следующего выстрела).
	savefile->Write( &bearHitTarget, sizeof(bearHitTarget) );

	// [EN] Save bear scale/size state (1 at launch, then pixel scale during shrink, 0 when gone). / [RU] Сохранить состояние масштаба/размера медведя (1 при запуске, затем размер в пикселях при сжатии, 0 когда исчез).
	savefile->Write( &bearScale, sizeof(bearScale) );
	// [EN] Save bearIsShrinking flag (shrink animation currently running). / [RU] Сохранить флаг bearIsShrinking (анимация сжатия сейчас идёт).
	savefile->Write( &bearIsShrinking, sizeof(bearIsShrinking) );
	// [EN] Save GUI time in ms when the shrink animation started. / [RU] Сохранить время GUI в мс, когда началась анимация сжатия.
	savefile->Write( &bearShrinkStartTime, sizeof(bearShrinkStartTime) );

	// [EN] Save current turret angle in degrees (0..90). / [RU] Сохранить текущий угол турели в градусах (0..90).
	savefile->Write( &turretAngle, sizeof(turretAngle) );
	// [EN] Save last used turret launch force. / [RU] Сохранить последнюю использованную силу запуска турели.
	savefile->Write( &turretForce, sizeof(turretForce) );

	// [EN] Save current horizontal wind force (signed acceleration). / [RU] Сохранить текущую горизонтальную силу ветра (знаковое ускорение).
	savefile->Write( &windForce, sizeof(windForce) );
	// [EN] Save GUI time in ms when wind should next change. / [RU] Сохранить время GUI в мс, когда ветер должен измениться в следующий раз.
	savefile->Write( &windUpdateTime, sizeof(windUpdateTime) );

	// [EN] Local variable: number of BSEntity sprites currently in entities (also number to read back). / [RU] Локальная переменная: число спрайтов BSEntity в entities (его же нужно прочитать обратно).
	int numberOfEnts = entities.Num();
	// [EN] Save the sprite count so ReadFromSaveGame knows how many BSEntity records follow. / [RU] Сохранить количество спрайтов, чтобы ReadFromSaveGame знало, сколько записей BSEntity идёт дальше.
	savefile->Write( &numberOfEnts, sizeof(numberOfEnts) );

	// [EN] Local loop counter i over all sprites in the entities list. / [RU] Локальный счётчик цикла i по всем спрайтам списка entities.
	for ( int i=0; i<numberOfEnts; i++ ) {
		// [EN] Save each sprite's complete BSEntity state (name/size/color/position/velocity/fades). / [RU] Сохранить полное состояние каждого спрайта BSEntity (имя/размер/цвет/позицию/скорость/затухания).
		entities[i]->WriteToSaveGame( savefile );
	}

	// [EN] Local variable: reusable index of a special pointer inside entities. / [RU] Локальная переменная: переиспользуемый индекс специального указателя в entities.
	int index;
	// [EN] Find the turret sprite's index in entities (to reconnect the turret pointer on load). / [RU] Найти индекс спрайта турели в entities (чтобы восстановить указатель turret при загрузке).
	index = entities.FindIndex( turret );
	// [EN] Save turret index. / [RU] Сохранить индекс турели.
	savefile->Write( &index, sizeof(index) );
	// [EN] Find the bear projectile's index in entities. / [RU] Найти индекс медведя-снаряда в entities.
	index = entities.FindIndex( bear );
	// [EN] Save bear index. / [RU] Сохранить индекс медведя.
	savefile->Write( &index, sizeof(index) );
	// [EN] Find the helicopter target's index in entities. / [RU] Найти индекс вертолёта-мишени в entities.
	index = entities.FindIndex( helicopter );
	// [EN] Save helicopter index. / [RU] Сохранить индекс вертолёта.
	savefile->Write( &index, sizeof(index) );
	// [EN] Find the goal/balloons sprite's index in entities. / [RU] Найти индекс спрайта мишени/шариков в entities.
	index = entities.FindIndex( goal );
	// [EN] Save goal index. / [RU] Сохранить индекс мишени.
	savefile->Write( &index, sizeof(index) );
	// [EN] Find the wind indicator sprite's index in entities. / [RU] Найти индекс спрайта индикатора ветра в entities.
	index = entities.FindIndex( wind );
	// [EN] Save wind index. / [RU] Сохранить индекс ветра.
	savefile->Write( &index, sizeof(index) );
	// [EN] Find the gunblast muzzle-flash sprite's index in entities. / [RU] Найти индекс спрайта вспышки выстрела в entities.
	index = entities.FindIndex( gunblast );
	// [EN] Save gunblast index. / [RU] Сохранить индекс вспышки.
	savefile->Write( &index, sizeof(index) );
}

/*
=============================
idGameBearShootWindow::ReadFromSaveGame
=============================
*/
/*
====================
[EN] idGameBearShootWindow::ReadFromSaveGame: restores the arcade state saved by
     WriteToSaveGame. Reads base idWindow data, deletes old sprites, restores
     the four GUI flags and all scalar state/fields in the same order, reads the
     sprite count, allocates a new BSEntity for each saved sprite and asks it to
     read itself, then restores the six special pointers (turret, bear,
     helicopter, goal, wind, gunblast) from saved list indices. Original code
     indexes entities[index] without a range check, so a corrupted/mismatched
     save could misbehave; a normal save written by this same class is valid.
[RU] idGameBearShootWindow::ReadFromSaveGame: восстанавливает состояние аркады,
     записанное WriteToSaveGame. Читает базовые данные idWindow, удаляет старые
     спрайты, восстанавливает четыре флага GUI и все скалярные поля в том же
     порядке, читает число спрайтов, создаёт новый BSEntity для каждого и просит
     его прочитать себя, затем восстанавливает шесть специальных указателей
     (turret, bear, helicopter, goal, wind, gunblast) по сохранённым индексам.
     В оригинале entities[index] используется без проверки диапазона, поэтому
     повреждённое/несовместимое сохранение может сломать загрузку; обычное
     сохранение этого же класса корректно.
@param savefile [EN] Savegame file open for reading / [RU] Файл сохранения, открытый для чтения
====================
*/
void idGameBearShootWindow::ReadFromSaveGame( idFile *savefile ) {
	// [EN] Read base idWindow state first (must match the base write call). / [RU] Сначала прочитать базовое состояние idWindow (должно совпадать с записью базы).
	idWindow::ReadFromSaveGame( savefile );

	// Remove all existing entities
	// [EN] Existing comment "Remove all existing entities" above: free the old BSEntity list before loading saved sprites. / [RU] Существующий комментарий «Remove all existing entities» выше: освободить старый список BSEntity перед загрузкой сохранённых спрайтов.
	entities.DeleteContents(true);

	// [EN] Restore gamerunning flag. / [RU] Восстановить флаг gamerunning.
	gamerunning.ReadFromSaveGame( savefile );
	// [EN] Restore onFire flag. / [RU] Восстановить флаг onFire.
	onFire.ReadFromSaveGame( savefile );
	// [EN] Restore onContinue flag. / [RU] Восстановить флаг onContinue.
	onContinue.ReadFromSaveGame( savefile );
	// [EN] Restore onNewGame flag. / [RU] Восстановить флаг onNewGame.
	onNewGame.ReadFromSaveGame( savefile );

	// [EN] Restore fixed simulation step in seconds. / [RU] Восстановить фиксированный шаг симуляции в секундах.
	savefile->Read( &timeSlice, sizeof(timeSlice) );
	// [EN] Restore remaining countdown seconds. / [RU] Восстановить оставшиеся секунды таймера.
	savefile->Read( &timeRemaining, sizeof(timeRemaining) );
	// [EN] Restore game-over flag. / [RU] Восстановить флаг конца игры.
	savefile->Read( &gameOver, sizeof(gameOver) );

	// [EN] Restore current level. / [RU] Восстановить текущий уровень.
	savefile->Read( &currentLevel, sizeof(currentLevel) );
	// [EN] Restore score/hit count. / [RU] Восстановить счёт/число попаданий.
	savefile->Read( &goalsHit, sizeof(goalsHit) );
	// [EN] Restore pending score-update flag. / [RU] Восстановить флаг отложенного обновления счёта.
	savefile->Read( &updateScore, sizeof(updateScore) );
	// [EN] Restore bearHitTarget flag. / [RU] Восстановить флаг bearHitTarget.
	savefile->Read( &bearHitTarget, sizeof(bearHitTarget) );

	// [EN] Restore bear scale/size state. / [RU] Восстановить состояние масштаба/размера медведя.
	savefile->Read( &bearScale, sizeof(bearScale) );
	// [EN] Restore bearIsShrinking flag. / [RU] Восстановить флаг bearIsShrinking.
	savefile->Read( &bearIsShrinking, sizeof(bearIsShrinking) );
	// [EN] Restore shrink start time (GUI ms). / [RU] Восстановить время начала сжатия (мс GUI).
	savefile->Read( &bearShrinkStartTime, sizeof(bearShrinkStartTime) );

	// [EN] Restore turret angle in degrees. / [RU] Восстановить угол турели в градусах.
	savefile->Read( &turretAngle, sizeof(turretAngle) );
	// [EN] Restore last turret launch force. / [RU] Восстановить последнюю силу запуска турели.
	savefile->Read( &turretForce, sizeof(turretForce) );

	// [EN] Restore wind force. / [RU] Восстановить силу ветра.
	savefile->Read( &windForce, sizeof(windForce) );
	// [EN] Restore wind update time. / [RU] Восстановить время обновления ветра.
	savefile->Read( &windUpdateTime, sizeof(windUpdateTime) );

	// [EN] Local variable: number of saved BSEntity records to read. / [RU] Локальная переменная: число сохранённых записей BSEntity для чтения.
	int numberOfEnts;
	// [EN] Read sprite count. / [RU] Прочитать количество спрайтов.
	savefile->Read( &numberOfEnts, sizeof(numberOfEnts) );

	// [EN] Loop over saved sprites, allocating and restoring each one. / [RU] Цикл по сохранённым спрайтам: создать и восстановить каждый.
	for ( int i=0; i<numberOfEnts; i++ ) {
		// [EN] Local pointer to the newly allocated sprite being restored. / [RU] Локальный указатель на создаваемый спрайт, который восстанавливается.
		BSEntity *ent;

		// [EN] Allocate a new empty sprite bound to this window (so its save helpers work). / [RU] Создать новый пустой спрайт, привязанный к этому окну (чтобы работали его помощники сохранения).
		ent = new BSEntity( this );
		// [EN] Restore the sprite's saved fields/material from the stream and attach it to this window. / [RU] Восстановить сохранённые поля/материал спрайта из потока и привязать его к этому окну.
		ent->ReadFromSaveGame( savefile, this );
		// [EN] Append the restored sprite to the owning list (restores list order and saved indices). / [RU] Добавить восстановленный спрайт в список (восстанавливает порядок и сохранённые индексы).
		entities.Append( ent );
	}

	// [EN] Local variable: saved index to read and reconnect to a special pointer. / [RU] Локальная переменная: сохранённый индекс для чтения и привязки к специальному указателю.
	int index;
	// [EN] Read saved turret index. / [RU] Прочитать сохранённый индекс турели.
	savefile->Read( &index, sizeof(index) );
	// [EN] Reconnect turret pointer to the restored sprite at entities[index] (no bounds check in original). / [RU] Восстановить указатель turret на спрайт entities[index] (без проверки границ в оригинале).
	turret = entities[index];
	// [EN] Read saved bear index. / [RU] Прочитать сохранённый индекс медведя.
	savefile->Read( &index, sizeof(index) );
	// [EN] Reconnect bear pointer to entities[index]. / [RU] Восстановить указатель bear на entities[index].
	bear = entities[index];
	// [EN] Read saved helicopter index. / [RU] Прочитать сохранённый индекс вертолёта.
	savefile->Read( &index, sizeof(index) );
	// [EN] Reconnect helicopter pointer to entities[index]. / [RU] Восстановить указатель helicopter на entities[index].
	helicopter = entities[index];
	// [EN] Read saved goal index. / [RU] Прочитать сохранённый индекс мишени.
	savefile->Read( &index, sizeof(index) );
	// [EN] Reconnect goal pointer to entities[index]. / [RU] Восстановить указатель goal на entities[index].
	goal = entities[index];
	// [EN] Read saved wind index. / [RU] Прочитать сохранённый индекс ветра.
	savefile->Read( &index, sizeof(index) );
	// [EN] Reconnect wind pointer to entities[index]. / [RU] Восстановить указатель wind на entities[index].
	wind = entities[index];
	// [EN] Read saved gunblast index. / [RU] Прочитать сохранённый индекс вспышки.
	savefile->Read( &index, sizeof(index) );
	// [EN] Reconnect gunblast pointer to entities[index]. / [RU] Восстановить указатель gunblast на entities[index].
	gunblast = entities[index];
}

/*
=============================
idGameBearShootWindow::ResetGameState
=============================
*/
/*
====================
[EN] idGameBearShootWindow::ResetGameState: puts all game-logic variables into
     a fresh session state: stops running, clears Game Over and the Fire/
     Continue/New Game flags, sets a fixed 16 ms simulation step, 60 seconds on
     the clock, zero score, no pending score update/no bear hit, level 1,
     zero turret angle, default launch force 200, zero wind/update time and
     full-size, non-shrinking bear (scale 1, start time 0). It does NOT move
     or show/hide the sprites and does NOT reset bearTurretAngle/Force cvars -
     UpdateGame's New Game block does that separately. Affects only the
     arcade session.
[RU] idGameBearShootWindow::ResetGameState: приводит логические переменные игры
     к началу новой сессии: останавливает игру, сбрасывает Game Over и флаги
     Fire/Continue/New Game, задаёт фиксированный шаг 16 мс, 60 секунд на
     таймере, нулевой счёт, отсутствие отложенного счёта/попадания, уровень 1,
     нулевой угол турели, силу запуска по умолчанию 200, нулевой ветер/время
     его обновления и полный, не сжимающийся размер медведя (масштаб 1, время
     старта 0). Функция НЕ перемещает и не показывает/не скрывает спрайты и НЕ
     сбрасывает cvar bearTurretAngle/Force — это отдельно делает блок New Game
     в UpdateGame. Влияет только на сессию аркады.
====================
*/
void idGameBearShootWindow::ResetGameState() {
	// [EN] Game loop is stopped until started by onNewGame. / [RU] Игровой цикл остановлен до запуска через onNewGame.
	gamerunning = false;
	// [EN] Clear Game Over state. / [RU] Сбросить состояние Game Over.
	gameOver = false;
	// [EN] Clear Fire-button trigger flag. / [RU] Сбросить флаг-триггер кнопки Fire.
	onFire = false;
	// [EN] Clear Continue flag. / [RU] Сбросить флаг Continue.
	onContinue = false;
	// [EN] Clear New Game flag. / [RU] Сбросить флаг New Game.
	onNewGame = false;

	// Game moves forward 16 milliseconds every frame
	// [EN] Existing comment above: fixed 16 ms simulation step (0.016 s) used for every bear/wind/fade update regardless of real frame time. / [RU] Существующий комментарий выше: фиксированный шаг 16 мс (0.016 с) для каждого обновления медведя/ветра/затухания независимо от реального времени кадра.
	timeSlice = 0.016f;
	// [EN] Countdown starts at 60 seconds. / [RU] Обратный отсчёт начинается с 60 секунд.
	timeRemaining = 60.f;
	// [EN] Score (successful hits) starts at zero. / [RU] Счёт (успешные попадания) начинается с нуля.
	goalsHit = 0;
	// [EN] No score update is pending yet. / [RU] Обновление счёта пока не требуется.
	updateScore = false;
	// [EN] Current bear shot has not hit the target yet. / [RU] Текущий выстрел медведем ещё не попал в цель.
	bearHitTarget = false;
	// [EN] Start at level 1 (slowest helicopter, initial speed 0). / [RU] Начать с уровня 1 (самый медленный вертолёт, начальная скорость 0).
	currentLevel = 1;
	// [EN] Turret aims straight along the angle-zero axis. / [RU] Турель направлена по оси нулевого угла.
	turretAngle = 0.f;
	// [EN] Default turret launch force 200 (matches the bearTurretForce cvar default). / [RU] Сила запуска турели по умолчанию 200 (совпадает с значением cvar bearTurretForce).
	turretForce = 200.f;
	// [EN] No horizontal wind on a fresh game. / [RU] В начале новой игры горизонтального ветра нет.
	windForce = 0.f;
	// [EN] Wind update time 0 so the first UpdateGame frame immediately randomizes wind (current GUI time > 0). / [RU] Время обновления ветра 0, поэтому первый же кадр UpdateGame сразу выбирает случайный ветер (текущее время GUI > 0).
	windUpdateTime = 0;

	// [EN] Bear is not shrinking. / [RU] Медведь не сжимается.
	bearIsShrinking = false;
	// [EN] No shrink start timestamp yet. / [RU] Время начала сжатия ещё не задано.
	bearShrinkStartTime = 0;
	// [EN] Bear is at full initial scale/size flag 1. / [RU] Медведь в полном начальном размере, флаг масштаба 1.
	bearScale = 1.f;
}

/*
=============================
idGameBearShootWindow::CommonInit
=============================
*/
/*
====================
[EN] idGameBearShootWindow::CommonInit: one-time setup called by both
     constructors. It precaches four arcade sound shaders and three materials
     that are loaded/swapped dynamically at runtime, resets the game state and
     creates all seven BSEntity sprites with their textures, sizes and initial
     positions: turret, turret base, bear (hidden), helicopter, goal/balloons,
     wind indicator and gunblast (hidden). Sprites are appended to entities;
     Draw later renders them in reverse list order. Affects only this GUI
     mini-game's visuals, motion and sounds.
[RU] idGameBearShootWindow::CommonInit: однократная настройка, вызываемая обоими
     конструкторами. Предзагружает четыре звуковых шейдера аркады и три
     материала, которые подгружаются/меняются динамически во время игры,
     сбрасывает состояние и создаёт все семь спрайтов BSEntity с текстурами,
     размерами и начальными позициями: турель, основание турели, медведь
     (скрыт), вертолёт, мишень/шарики, индикатор ветра и вспышка (скрыта).
     Спрайты добавляются в entities; Draw затем рисует их в обратном порядке.
     Влияет только на графику, движение и звуки этой мини-игры GUI.
====================
*/
void idGameBearShootWindow::CommonInit() {
	// [EN] Local temporary pointer used to construct each sprite and keep it in entities. / [RU] Локальный временный указатель для создания каждого спрайта и помещения его в entities.
	BSEntity *			ent;

	// Precache sounds
	// [EN] Existing comment "Precache sounds" above: register arcade_beargroan (bear groan when the target drops after a hit) so it is ready for direct playback. / [RU] Существующий комментарий «Precache sounds» выше: зарегистрировать arcade_beargroan (стон медведя при падении цели после попадания), чтобы звук был готов к прямому воспроизведению.
	declManager->FindSound( "arcade_beargroan" );
	// [EN] Precache arcade_sargeshoot (turret firing sound played when a bear is launched). / [RU] Предзагрузить arcade_sargeshoot (звук выстрела турели при запуске медведя).
	declManager->FindSound( "arcade_sargeshoot" );
	// [EN] Precache arcade_balloonpop (balloon pop on hitting the helicopter or bouncing on the ground). / [RU] Предзагрузить arcade_balloonpop (лопание шарика при попадании в вертолёт или отскоке от земли).
	declManager->FindSound( "arcade_balloonpop" );
	// [EN] Precache arcade_levelcomplete1 (fanfare played every 5 hits when the level increases). / [RU] Предзагрузить arcade_levelcomplete1 (фанфары каждые 5 попаданий при повышении уровня).
	declManager->FindSound( "arcade_levelcomplete1" );

	// Precache dynamically used materials
	// [EN] Existing comment "Precache dynamically used materials" above: load helicopter_broken (shown after the helicopter is hit). / [RU] Существующий комментарий «Precache dynamically used materials» выше: загрузить helicopter_broken (показывается после попадания в вертолёт).
	declManager->FindMaterial( "game/bearshoot/helicopter_broken" );
	// [EN] Precache goal_dead (dead/falling target texture after a hit). / [RU] Предзагрузить goal_dead (текстура мёртвой/падающей мишени после попадания).
	declManager->FindMaterial( "game/bearshoot/goal_dead" );
	// [EN] Precache gun_blast (muzzle flash texture swapped in when the turret fires). / [RU] Предзагрузить gun_blast (текстура вспышки, включаемая при выстреле турели).
	declManager->FindMaterial( "game/bearshoot/gun_blast" );

	// [EN] Reset all gameplay variables/flags to a fresh game before building sprites. / [RU] Сбросить все игровые переменные/флаги к новой игре перед созданием спрайтов.
	ResetGameState();

	// [EN] Create the turret sprite (the cannon that aims and launches bears). / [RU] Создать спрайт турели (пушка, которая целится и запускает медведя).
	ent = new BSEntity( this );
	// [EN] Remember turret sprite pointer for rotation in UpdateGame. / [RU] Запомнить указатель спрайта турели для поворота в UpdateGame.
	turret = ent;
	// [EN] Turret texture game/bearshoot/turret. / [RU] Текстура турели game/bearshoot/turret.
	ent->SetMaterial( "game/bearshoot/turret" );
	// [EN] Turret quad size 272 x 144 GUI units. / [RU] Размер квада турели 272 x 144 единицы GUI.
	ent->SetSize( 272, 144 );
	// [EN] Turret left edge at x = -44 GUI units. / [RU] Левый край турели по x = -44 единицы GUI.
	ent->position.x = -44;
	// [EN] Turret top edge at y = 260 GUI units. / [RU] Верхний край турели по y = 260 единиц GUI.
	ent->position.y = 260;
	// [EN] Append turret to the entity list (list owns it and deletes it later). / [RU] Добавить турель в список сущностей (список владеет ею и позже удалит).
	entities.Append( ent );

	// [EN] Create the static turret base/stand sprite. / [RU] Создать спрайт неподвижного основания/стойки турели.
	ent = new BSEntity( this );
	// [EN] Base texture game/bearshoot/turret_base. / [RU] Текстура основания game/bearshoot/turret_base.
	ent->SetMaterial( "game/bearshoot/turret_base" );
	// [EN] Turret base size 144 x 160 GUI units. / [RU] Размер основания турели 144 x 160 единиц GUI.
	ent->SetSize( 144, 160 );
	// [EN] Turret base left x = 16. / [RU] Левый край основания по x = 16.
	ent->position.x = 16;
	// [EN] Turret base top y = 280. / [RU] Верхний край основания по y = 280.
	ent->position.y = 280;
	// [EN] Append base to entities (no named pointer needed; drawn behind the turret because it is appended later and Draw runs backwards). / [RU] Добавить основание в entities (именованный указатель не нужен; рисуется под турелью, так как добавлено позже, а Draw идёт с конца).
	entities.Append( ent );

	// [EN] Create the bear projectile sprite (hidden until the first Fire). / [RU] Создать спрайт медведя-снаряда (скрыт до первого Fire).
	ent = new BSEntity( this );
	// [EN] Remember bear pointer for physics/collision/shrink logic. / [RU] Запомнить указатель медведя для физики/столкновений/сжатия.
	bear = ent;
	// [EN] Bear texture game/bearshoot/bear. / [RU] Текстура медведя game/bearshoot/bear.
	ent->SetMaterial( "game/bearshoot/bear" );
	// [EN] Initial bear size BEAR_SIZE x BEAR_SIZE (24 x 24 GUI units). / [RU] Начальный размер медведя BEAR_SIZE x BEAR_SIZE (24 x 24 единицы GUI).
	ent->SetSize( BEAR_SIZE, BEAR_SIZE );
	// [EN] Hide the bear until the player fires; hidden sprites are not drawn/updated. / [RU] Скрыть медведя до выстрела; скрытые спрайты не рисуются и не обновляются.
	ent->SetVisible( false );
	// [EN] Bear starts at x = 0 (repositioned to the muzzle in UpdateButtons). / [RU] Медведь стартует в x = 0 (позиция у дула задаётся в UpdateButtons).
	ent->position.x = 0;
	// [EN] Bear starts at y = 0. / [RU] Медведь стартует в y = 0.
	ent->position.y = 0;
	// [EN] Append bear to entities; the list owns it. / [RU] Добавить медведя в entities; список владеет им.
	entities.Append( ent );

	// [EN] Create the helicopter target sprite. / [RU] Создать спрайт вертолёта-мишени.
	ent = new BSEntity( this );
	// [EN] Remember helicopter pointer for hit movement and vertical patrol. / [RU] Запомнить указатель вертолёта для падения после попадания и вертикального движения.
	helicopter = ent;
	// [EN] Helicopter texture game/bearshoot/helicopter. / [RU] Текстура вертолёта game/bearshoot/helicopter.
	ent->SetMaterial( "game/bearshoot/helicopter" );
	// [EN] Helicopter drawn/hit-box size 64 x 64 GUI units. / [RU] Размер отрисовки/области попадания вертолёта 64 x 64 единицы GUI.
	ent->SetSize( 64, 64 );
	// [EN] Helicopter starts at x = 550 (right side target area). / [RU] Вертолёт стартует в x = 550 (область мишени справа).
	ent->position.x = 550;
	// [EN] Helicopter starts at y = 100 (upper part of the arcade screen). / [RU] Вертолёт стартует в y = 100 (верхняя часть экрана автомата).
	ent->position.y = 100;
	// [EN] Append helicopter to entities. / [RU] Добавить вертолёт в entities.
	entities.Append( ent );

	// [EN] Create the goal/balloons sprite shown under the helicopter. / [RU] Создать спрайт мишени/шариков под вертолётом.
	ent = new BSEntity( this );
	// [EN] Remember goal pointer; it follows the helicopter and changes texture when hit. / [RU] Запомнить указатель мишени; она следует за вертолётом и меняет текстуру при попадании.
	goal = ent;
	// [EN] Goal texture game/bearshoot/goal. / [RU] Текстура мишени game/bearshoot/goal.
	ent->SetMaterial( "game/bearshoot/goal" );
	// [EN] Goal drawn size 64 x 64 GUI units. / [RU] Размер мишени 64 x 64 единицы GUI.
	ent->SetSize( 64, 64 );
	// [EN] Goal starts at x = 550 (aligned with helicopter). / [RU] Мишень стартует в x = 550 (выровнена с вертолётом).
	ent->position.x = 550;
	// [EN] Goal starts at y = 164 (below the helicopter at y = 100). / [RU] Мишень стартует в y = 164 (под вертолётом на y = 100).
	ent->position.y = 164;
	// [EN] Append goal to entities. / [RU] Добавить мишень в entities.
	entities.Append( ent );

	// [EN] Create the wind indicator arrow sprite (bottom-right of the arcade screen). / [RU] Создать спрайт стрелки-индикатора ветра (внизу справа на экране автомата).
	ent = new BSEntity( this );
	// [EN] Remember wind pointer to update its rotation/width/position. / [RU] Запомнить указатель ветра для обновления его поворота/ширины/позиции.
	wind = ent;
	// [EN] Wind texture game/bearshoot/wind. / [RU] Текстура ветра game/bearshoot/wind.
	ent->SetMaterial( "game/bearshoot/wind" );
	// [EN] Wind indicator full size 100 x 40 GUI units (width later scaled by wind strength). / [RU] Полный размер индикатора ветра 100 x 40 единиц GUI (ширина позже масштабируется по силе ветра).
	ent->SetSize( 100, 40 );
	// [EN] Wind indicator x = 500 (right anchor; negative wind offsets it left). / [RU] Индикатор ветра x = 500 (правый якорь; отрицательный ветер сдвигает его влево).
	ent->position.x = 500;
	// [EN] Wind indicator y = 430 (near bottom of the 480-unit GUI design). / [RU] Индикатор ветра y = 430 (близко к низу дизайна GUI 480 единиц).
	ent->position.y = 430;
	// [EN] Append wind indicator to entities. / [RU] Добавить индикатор ветра в entities.
	entities.Append( ent );

	// [EN] Create the muzzle-flash sprite (hidden until a shot). / [RU] Создать спрайт вспышки выстрела (скрыт до выстрела).
	ent = new BSEntity( this );
	// [EN] Remember gunblast pointer to position/show/fade it on firing. / [RU] Запомнить указатель вспышки для позиционирования/показа/затухания при выстреле.
	gunblast = ent;
	// [EN] Gunblast texture game/bearshoot/gun_blast. / [RU] Текстура вспышки game/bearshoot/gun_blast.
	ent->SetMaterial( "game/bearshoot/gun_blast" );
	// [EN] Gunblast size 64 x 64 GUI units. / [RU] Размер вспышки 64 x 64 единицы GUI.
	ent->SetSize( 64, 64 );
	// [EN] Hidden at startup; UpdateButtons shows it and sets fadeOut so it disappears after a shot. / [RU] Скрыта при старте; UpdateButtons показывает её и включает fadeOut, чтобы она исчезла после выстрела.
	ent->SetVisible( false );
	// [EN] Append gunblast to entities (its position remains (0,0) until the first shot sets it). / [RU] Добавить вспышку в entities (позиция остаётся (0,0), пока первый выстрел её не задаст).
	entities.Append( ent );
}

/*
=============================
idGameBearShootWindow::HandleEvent
=============================
*/
/*
====================
[EN] idGameBearShootWindow::HandleEvent: input hook for the arcade window. It
     first forwards the event to idWindow::HandleEvent so focus/capturing of
     embedded children and standard window behavior work, then inspects key
     events: key releases (evValue2 == 0) and any key other than mouse button 1
     simply return the base result. The left-mouse-down branch is intentionally
     empty in this version, so this override changes no game logic by itself
     (the actual mini-game buttons are handled through GUI scripts/flags). Only
     the mini-game window input path is involved.
[RU] idGameBearShootWindow::HandleEvent: обработчик ввода окна аркады. Сначала
     передаёт событие в idWindow::HandleEvent, чтобы работали фокус/захват
     вложенных дочерних окон и стандартное поведение окна, затем проверяет
     события клавиш: отпускание клавиши (evValue2 == 0) и любая клавиша кроме
     левой кнопки мыши просто возвращают результат базы. Ветка нажатия левой
     кнопки мыши в этой версии намеренно пустая, поэтому сам по себе override
     не меняет игровую логику (реальные кнопки мини-игры обрабатываются через
     скрипты/флаги GUI). Затрагивается только путь ввода окна мини-игры.
@param event [EN] Input system event (key/mouse/other) / [RU] Событие системы ввода (клавиша/мышь/другое)
@param updateVisuals [EN] Optional output flag set by base handler if redraw is needed / [RU] Необязательный выходной флаг: база ставит его, если нужна перерисовка
@return [EN] Command string produced by the base window handler (usually empty/unchanged) / [RU] Строка команды базового обработчика окна (обычно пустая/без изменений)
====================
*/
const char *idGameBearShootWindow::HandleEvent(const sysEvent_t *event, bool *updateVisuals) {
	// [EN] Local variable: key code or button number from the event (valid for SE_KEY). / [RU] Локальная переменная: код клавиши или номер кнопки из события (для SE_KEY).
	int key = event->evValue;

	// need to call this to allow proper focus and capturing on embedded children
	// [EN] Existing comment above: let idWindow handle focus/capture/embedded children first and keep its returned command string. / [RU] Существующий комментарий выше: сначала позволить idWindow обработать фокус/захват/вложенные окна и сохранить возвращённую им строку команды.
	const char *ret = idWindow::HandleEvent(event, updateVisuals);

	// [EN] Only inspect key/button events here; non-key events just return the base result. / [RU] Здесь проверяем только события клавиш/кнопок; остальные события просто возвращают результат базы.
	if ( event->evType == SE_KEY ) {

		// [EN] evValue2 is the key-down flag: 0 means key release, so ignore it and return the base result. / [RU] evValue2 — флаг нажатия: 0 означает отпускание клавиши, поэтому игнорируем и возвращаем результат базы.
		if ( !event->evValue2 ) {
			// [EN] Return base handler result on key release. / [RU] Вернуть результат базового обработчика при отпускании клавиши.
			return ret;
		}
		// [EN] Check for left mouse button while it is pressed. / [RU] Проверить левую кнопку мыши в момент нажатия.
		if ( key == K_MOUSE1) {
			// [EN] Existing comment "Mouse was clicked": the if-branch below is intentionally empty, so left-click triggers no C++ action here in the original code. / [RU] Существующий комментарий «Mouse was clicked»: ветка if ниже намеренно пустая, поэтому клик левой кнопкой не вызывает здесь никакого C++-действия в оригинале.
			// Mouse was clicked
		} else {
			// [EN] Any other pressed key: stop and return base handler result. / [RU] Любая другая нажатая клавиша: выйти и вернуть результат базового обработчика.
			return ret;
		}
	}

	// [EN] Return the base handler's command string (also the result for non-key events and mouse click). / [RU] Вернуть строку команды базового обработчика (также результат для не-клавишных событий и клика мышью).
	return ret;
}

/*
=============================
idGameBearShootWindow::ParseInternalVar
=============================
*/
/*
====================
[EN] idGameBearShootWindow::ParseInternalVar: parses the window's own boolean
     properties from a .gui definition: "gamerunning", "onFire", "onContinue"
     and "onNewGame" (case-insensitive names), reading a bool from the parser
     and returning true if handled. All other property names are delegated to
     idWindow::ParseInternalVar. Lets .gui files preconfigure the arcade flags;
     affects only the mini-game window setup.
[RU] idGameBearShootWindow::ParseInternalVar: разбирает собственные булевы
     свойства окна из .gui-описания: "gamerunning", "onFire", "onContinue" и
     "onNewGame" (имена без учёта регистра), читая bool из парсера и возвращая
     true при обработке. Все остальные имена передаются в
     idWindow::ParseInternalVar. Позволяет .gui-файлам заранее задать флаги
     аркады; влияет только на настройку окна мини-игры.
@param _name [EN] Property/variable name token from the .gui file / [RU] Имя свойства/переменной из .gui-файла
@param src [EN] Parser positioned at the property value / [RU] Парсер, стоящий на значении свойства
@return [EN] true if this class consumed the property, false to fall back / [RU] true, если свойство обработано здесь; false — передать базе
====================
*/
bool idGameBearShootWindow::ParseInternalVar(const char *_name, idParser *src) {
	// [EN] Case-insensitive check for the game-running flag name. / [RU] Проверка имени флага запуска игры без учёта регистра.
	if ( idStr::Icmp(_name, "gamerunning") == 0 ) {
		// [EN] Read boolean value into gamerunning (controls whether UpdateGame runs the simulation). / [RU] Прочитать bool в gamerunning (управляет тем, запускает ли UpdateGame симуляцию).
		gamerunning = src->ParseBool();
		// [EN] Property handled successfully. / [RU] Свойство успешно обработано.
		return true;
	}
	// [EN] Match "onFire" property (Fire button trigger). / [RU] Совпадение свойства "onFire" (триггер кнопки Fire).
	if ( idStr::Icmp(_name, "onFire") == 0 ) {
		// [EN] Parse bool into onFire. / [RU] Разобрать bool в onFire.
		onFire = src->ParseBool();
		// [EN] Property handled. / [RU] Свойство обработано.
		return true;
	}
	// [EN] Match "onContinue" property (Continue after Game Over). / [RU] Совпадение свойства "onContinue" (продолжение после Game Over).
	if ( idStr::Icmp(_name, "onContinue") == 0 ) {
		// [EN] Parse bool into onContinue. / [RU] Разобрать bool в onContinue.
		onContinue = src->ParseBool();
		// [EN] Property handled. / [RU] Свойство обработано.
		return true;
	}
	// [EN] Match "onNewGame" property (start/reset new game). / [RU] Совпадение свойства "onNewGame" (запуск/сброс новой игры).
	if ( idStr::Icmp(_name, "onNewGame") == 0 ) {
		// [EN] Parse bool into onNewGame. / [RU] Разобрать bool в onNewGame.
		onNewGame = src->ParseBool();
		// [EN] Property handled. / [RU] Свойство обработано.
		return true;
	}

	// [EN] Not our property: let idWindow parse standard window properties; return whether it handled them. / [RU] Не наше свойство: пусть idWindow разбирает стандартные свойства окна; вернуть, обработал ли он их.
	return idWindow::ParseInternalVar(_name, src);
}

/*
=============================
idGameBearShootWindow::GetWinVarByName
=============================
*/
/*
====================
[EN] idGameBearShootWindow::GetWinVarByName: resolves GUI-script variable names
     to this window's own idWinBool flags - "gamerunning", "onFire",
     "onContinue" and "onNewGame" (case-insensitive) - so .gui scripts/buttons
     can read or set them. The local retVar is NULL initially; if a name
     matched, that pointer is returned. Unknown names fall back to
     idWindow::GetWinVarByName with winLookup and owner. Affects only mini-game
     control via GUI scripts.
[RU] idGameBearShootWindow::GetWinVarByName: сопоставляет имена переменных
     GUI-скриптов с собственными флагами idWinBool окна — "gamerunning",
     "onFire", "onContinue" и "onNewGame" (без учёта регистра), — чтобы
     .gui-скрипты/кнопки могли читать или задавать их. Локальный retVar изначально
     NULL; если имя совпало, возвращается этот указатель. Неизвестные имена
     передаются в idWindow::GetWinVarByName с winLookup и owner. Влияет только
     на управление мини-игрой из скриптов GUI.
@param _name [EN] Requested GUI variable name / [RU] Запрошенное имя переменной GUI
@param winLookup [EN] Passed to base lookup (window-variable lookup mode) / [RU] Передаётся в базовый поиск (режим поиска переменных окна)
@param owner [EN] Optional output owner draw-window pointer for base lookup / [RU] Необязательный выходной указатель окна-владельца для базового поиска
@return [EN] Pointer to the matching idWinBool, or the base-class lookup result / [RU] Указатель на подходящий idWinBool или результат поиска базового класса
====================
*/
idWinVar *idGameBearShootWindow::GetWinVarByName(const char *_name, bool winLookup, drawWin_t** owner) {
	// [EN] Local result pointer: NULL means no own flag matched yet. / [RU] Локальный указатель результата: NULL означает, что ни один собственный флаг пока не найден.
	idWinVar *retVar = NULL;

	// [EN] Match "gamerunning" variable name. / [RU] Совпадение имени переменной "gamerunning".
	if ( idStr::Icmp(_name, "gamerunning") == 0 ) {
		// [EN] Return pointer to this window's gamerunning flag. / [RU] Указатель на флаг gamerunning этого окна.
		retVar = &gamerunning;
	// [EN] Match "onFire" variable name. / [RU] Совпадение имени переменной "onFire".
	} else 	if ( idStr::Icmp(_name, "onFire") == 0 ) {
		// [EN] Point result at the onFire flag. / [RU] Направить результат на флаг onFire.
		retVar = &onFire;
	// [EN] Match "onContinue" variable name. / [RU] Совпадение имени переменной "onContinue".
	} else 	if ( idStr::Icmp(_name, "onContinue") == 0 ) {
		// [EN] Point result at the onContinue flag. / [RU] Направить результат на флаг onContinue.
		retVar = &onContinue;
	// [EN] Match "onNewGame" variable name. / [RU] Совпадение имени переменной "onNewGame".
	} else 	if ( idStr::Icmp(_name, "onNewGame") == 0 ) {
		// [EN] Point result at the onNewGame flag. / [RU] Направить результат на флаг onNewGame.
		retVar = &onNewGame;
	}

	// [EN] Did one of the four own names match? / [RU] Совпало ли одно из четырёх собственных имён?
	if(retVar) {
		// [EN] Return our flag before consulting the base class. / [RU] Вернуть собственный флаг, не обращаясь к базовому классу.
		return retVar;
	}

	// [EN] Unknown name: use standard idWindow variable lookup (with original winLookup/owner arguments). / [RU] Неизвестное имя: обычный поиск переменной в idWindow (с исходными аргументами winLookup/owner).
	return idWindow::GetWinVarByName(_name, winLookup, owner);
}

/*
=============================
idGameBearShootWindow::PostParse
=============================
*/
/*
====================
[EN] idGameBearShootWindow::PostParse: called by the GUI parser after a .gui
     window definition has been read. This override only forwards to
     idWindow::PostParse and adds no extra setup; all mini-game initialization
     is done in CommonInit/ResetGameState and GUI parsing. Affects only window
     parsing lifecycle, not gameplay directly.
[RU] idGameBearShootWindow::PostParse: вызывается парсером GUI после чтения
     определения окна из .gui. Этот override только передаёт управление в
     idWindow::PostParse и не добавляет своей настройки; вся инициализация
     мини-игры выполняется в CommonInit/ResetGameState и при разборе GUI.
     Влияет только на жизненный цикл разбора окна, а не на геймплей напрямую.
====================
*/
void idGameBearShootWindow::PostParse() {
	// [EN] Run base window post-parse processing (resolves inherited properties). / [RU] Выполнить базовую пост-обработку окна (разрешает унаследованные свойства).
	idWindow::PostParse();
}

/*
=============================
idGameBearShootWindow::Draw
=============================
*/
/*
====================
[EN] idGameBearShootWindow::Draw: the window's draw callback. Every time the GUI
     redraws this window it first advances the whole mini-game logic
     (UpdateGame) and then draws all BSEntity sprites in reverse list order
     (from the last appended to the first) through the cached device context.
     Because UpdateGame is called here with a fixed timeSlice, the mini-game
     advances once per Draw call. Affects only the arcade window picture/logic;
     time, x and y parameters from the base window draw signature are unused.
[RU] idGameBearShootWindow::Draw: обратный вызов отрисовки окна. При каждой
     перерисовке GUI это окно сначала продвигает всю логику мини-игры
     (UpdateGame), а затем рисует все спрайты BSEntity в обратном порядке
     списка (от последнего добавленного к первому) через сохранённый контекст
     устройства. Поскольку UpdateGame вызывается здесь с фиксированным
     timeSlice, мини-игра делает один шаг на каждый вызов Draw. Влияет только
     на картинку/логику окна аркады; параметры time, x и y из сигнатуры
     базового окна не используются.
@param time [EN] Current GUI time in ms (unused here) / [RU] Текущее время GUI в мс (здесь не используется)
@param x [EN] Window X position passed by base Draw (unused) / [RU] Позиция окна по X из базового Draw (не используется)
@param y [EN] Window Y position passed by base Draw (unused) / [RU] Позиция окна по Y из базового Draw (не используется)
====================
*/
void idGameBearShootWindow::Draw(int time, float x, float y) {
	// [EN] Local loop index used to iterate entities backwards for drawing. / [RU] Локальный индекс цикла для обратного обхода entities при отрисовке.
	int i;

	//Update the game every frame before drawing
	// [EN] Existing comment above: tick the entire mini-game (buttons, physics, wind, timer, score) before rendering. / [RU] Существующий комментарий выше: обновить всю мини-игру (кнопки, физику, ветер, таймер, счёт) перед отрисовкой.
	UpdateGame();

	// [EN] Loop from the last entity index down to 0: later-appended sprites are drawn first/behind, earlier sprites (turret) are drawn last/on top. / [RU] Цикл от последнего индекса к 0: добавленные позже спрайты рисуются первыми/позади, ранние (турель) — последними/поверх.
	for( i = entities.Num()-1; i >= 0; i-- ) {
		// [EN] Draw sprite i using the window's cached device context (only visible sprites actually draw). / [RU] Нарисовать спрайт i через сохранённый контекст окна (реально рисуются только видимые спрайты).
		entities[i]->Draw(dc);
	}
}

/*
=============================
idGameBearShootWindow::Activate
=============================
*/
/*
====================
[EN] idGameBearShootWindow::Activate: activation hook called when the window is
     opened/closed in the GUI. This original implementation ignores the
     activate argument, returns an empty command string and changes no state;
     the mini-game keeps its previous flags/sprites. Affects nothing directly.
[RU] idGameBearShootWindow::Activate: хук активации, вызываемый при
     открытии/закрытии окна в GUI. В оригинале аргумент activate игнорируется,
     возвращается пустая строка команды, состояние не меняется; мини-игра
     сохраняет прежние флаги/спрайты. Напрямую ни на что не влияет.
@param activate [EN] true when the window becomes active, false when deactivated (unused) / [RU] true при активации окна, false при деактивации (не используется)
@return [EN] Always an empty string / [RU] Всегда пустая строка
====================
*/
const char *idGameBearShootWindow::Activate(bool activate) {
	// [EN] Return empty command string; no activation logic in this class. / [RU] Вернуть пустую строку команды; своей логики активации в классе нет.
	return "";
}

/*
=============================
idGameBearShootWindow::UpdateTurret
=============================
*/
/*
====================
[EN] idGameBearShootWindow::UpdateTurret: computes turretAngle from the current
     mouse cursor position relative to the turret pivot (80,348): cursor vector
     is normalized, its dot product with the +X unit vector is taken, the angle
     is acos(dot) converted from radians to degrees and clamped to 0..90 degrees
     (up-right aiming quadrant). NOTE (original quirk): this helper is not
     called anywhere in the file; actual aiming reads the bearTurretAngle cvar
     in UpdateGame (the GUI script updates that cvar). If it were called it
     would only change the mini-game aiming angle.
[RU] idGameBearShootWindow::UpdateTurret: вычисляет turretAngle по позиции
     курсора мыши относительно оси турели (80,348): вектор курсора
     нормализуется, берётся скалярное произведение с единичным вектором +X,
     угол равен acos(dot) с переводом радиан в градусы и ограничивается
     0..90 градусов (квадрант прицеливания вверх-вправо). ПРИМЕЧАНИЕ
     (особенность оригинала): этот помощник нигде в файле не вызывается;
     реальное прицеливание читает cvar bearTurretAngle в UpdateGame (cvar
     обновляет скрипт GUI). Если бы он вызывался, менял бы только угол
     прицеливания мини-игры.
====================
*/
void idGameBearShootWindow::UpdateTurret() {
	// [EN] Local 2D point: cursor position relative to the turret pivot (reused for the direction vector). / [RU] Локальная 2D-точка: позиция курсора относительно оси турели (затем используется как вектор направления).
	idVec2	pt;
	// [EN] Local 2D point: turret pivot/origin (80,348) in GUI coordinates. / [RU] Локальная 2D-точка: ось/начало турели (80,348) в координатах GUI.
	idVec2	turretOrig;
	// [EN] Local 2D vector: +X reference direction (1,0) used for the dot product. / [RU] Локальный 2D-вектор: опорное направление +X (1,0) для скалярного произведения.
	idVec2	right;
	// [EN] Local scalars: dot product and resulting angle in degrees. / [RU] Локальные скаляры: скалярное произведение и итоговый угол в градусах.
	float	dot, angle;

	// [EN] Read cursor X in GUI coordinates from the local user interface. / [RU] Прочитать X курсора в координатах GUI из локального интерфейса.
	pt.x = gui->CursorX();
	// [EN] Read cursor Y in GUI coordinates. / [RU] Прочитать Y курсора в координатах GUI.
	pt.y = gui->CursorY();
	// [EN] Set turret pivot at (80,348) (muzzle/aim origin on the arcade screen). / [RU] Задать ось турели в (80,348) (начало прицела/дула на экране автомата).
	turretOrig.Set( 80.f, 348.f );

	// [EN] Vector from the turret pivot to the cursor. / [RU] Вектор от оси турели к курсору.
	pt = pt - turretOrig;
	// [EN] Normalize to unit length so the dot product is cos(angle) (zero vector edge case unchanged from original). / [RU] Нормализовать до единичной длины, чтобы скалярное произведение было cos(угла) (случай нулевого вектора как в оригинале).
	pt.NormalizeFast();

	// [EN] Reference +X direction component X = 1. / [RU] Компонента X опорного направления +X = 1.
	right.x = 1.f;
	// [EN] Reference +X direction component Y = 0. / [RU] Компонента Y опорного направления +X = 0.
	right.y = 0.f;

	// [EN] Dot product with +X equals the X component of the normalized cursor vector, i.e. cos(angle). / [RU] Скалярное произведение с +X равно X-компоненте нормализованного вектора курсора, то есть cos(угла).
	dot = pt * right;

	// [EN] Angle from +X axis in degrees: acos(dot), radians converted with RAD2DEG. / [RU] Угол от оси +X в градусах: acos(dot), радианы переводятся через RAD2DEG.
	angle = RAD2DEG( acosf( dot ) );

	// [EN] Clamp angle to the valid turret arc 0..90 degrees and store it. / [RU] Ограничить угол допустимой дугой турели 0..90 градусов и сохранить.
	turretAngle = idMath::ClampFloat( 0.f, 90.f, angle );
}

/*
=============================
idGameBearShootWindow::UpdateBear
=============================
*/
/*
====================
[EN] idGameBearShootWindow::UpdateBear: per-frame simulation of the flying bear.
     Steps: (1) add downward gravity to velocity.y and horizontal wind to
     velocity.x using timeSlice; (2) unless the shot already hit or the game is
     over, test the bear center against an inset rectangle of the helicopter
     (16 px left, 29 px right inset, 12 px top, 7 px bottom); on a hit switch
     the helicopter to its broken texture, make helicopter and goal fall
     (velocity.y = 230), play the balloon-pop sound, hide the bear, reflect its
     horizontal velocity only when moving right, scale velocity by 0.666, set
     bearHitTarget/updateScore and start shrinking; (3) at ground y > 380 clamp
     to 380 and either stop very slow bears (<25 speed) or bounce (flip y,
     halve velocity) and pop again if bearScale is non-zero; (4) rotate the bear
     to its velocity direction using atan2(dir.x,dir.y) degrees minus 90;
     (5) start shrinking if the bear passes x > 650 or on hit/bounce, record
     start time, compute scale each frame (2 s after hit, 0.75 s otherwise),
     multiply by BEAR_SIZE and SetSize; when the value goes negative, re-enable
     the Fire button, and after a successful hit respawn the goal/helicopter at
     their start positions in fading-in state with next-level speed. Original
     quirk: bearScale is reused as both a truthy start flag and the pixel size
     (1 - progress) * BEAR_SIZE, overwritten every shrink frame. Affects only
     the mini-game bear and target; the 3D world is untouched.
[RU] idGameBearShootWindow::UpdateBear: пошаговая симуляция летящего медведя.
     Шаги: (1) прибавить гравитацию вниз к velocity.y и горизонтальный ветер к
     velocity.x с учётом timeSlice; (2) пока выстрел не попал и игра не
     окончена, проверить центр медведя по уменьшенному прямоугольнику
     вертолёта (отступы 16 px слева, 29 px справа, 12 px сверху, 7 px снизу);
     при попадании включить сломанную текстуру вертолёта, заставить вертолёт и
     мишень падать (velocity.y = 230), проиграть звук лопнувшего шарика, скрыть
     медведя, отразить горизонтальную скорость только если он летел вправо,
     умножить скорость на 0.666, выставить bearHitTarget/updateScore и начать
     сжатие; (3) на земле при y > 380 прижать к 380 и либо остановить очень
     медленного медведя (<25), либо отскочить (инвертировать y, вдвое уменьшить
     скорость) и снова сыграть «поп», если bearScale ненулевой; (4) повернуть
     медведя по направлению скорости через atan2(dir.x,dir.y) в градусах минус
     90; (5) начать сжатие при x > 650 или при попадании/отскоке, запомнить
     время старта, каждый кадр считать масштаб (2 с после попадания, 0.75 с
     иначе), умножать на BEAR_SIZE и вызывать SetSize; когда значение станет
     отрицательным, снова включить кнопку Fire, а после попадания вернуть
     мишень/вертолёт на стартовые позиции с появлением и скоростью следующего
     уровня. Особенность оригинала: bearScale используется и как ненулевой флаг
     старта, и как размер в пикселях (1 - прогресс) * BEAR_SIZE, перезаписываясь
     каждый кадр сжатия. Влияет только на медведя и мишень мини-игры; 3D-мир не
     затрагивается.
====================
*/
void idGameBearShootWindow::UpdateBear() {
	// [EN] Local variable: current GUI time in milliseconds (used as shrink timestamp). / [RU] Локальная переменная: текущее время GUI в миллисекундах (метка времени сжатия).
	int time = gui->GetTime();
	// [EN] Local flag: set when this frame decided the bear should start shrinking (hit, bounce or leaving right edge). / [RU] Локальный флаг: в этом кадре решено начать сжатие медведя (попадание, отскок или уход за правый край).
	bool startShrink = false;

	// Apply gravity
	// [EN] Existing comment "Apply gravity" above: positive y is down, so gravity speeds up falling by BEAR_GRAVITY * timeSlice each step. / [RU] Существующий комментарий «Apply gravity» выше: положительный y направлен вниз, поэтому гравитация увеличивает скорость падения на BEAR_GRAVITY * timeSlice каждый шаг.
	bear->velocity.y += BEAR_GRAVITY * timeSlice;

	// Apply wind
	// [EN] Existing comment "Apply wind" above: horizontal acceleration windForce shifts the bear left/right each step. / [RU] Существующий комментарий «Apply wind» выше: горизонтальное ускорение windForce сдвигает медведя влево/вправо каждый шаг.
	bear->velocity.x += windForce * timeSlice;

	// Check for collisions
	// [EN] Existing comment "Check for collisions" above: only test the helicopter hit if this shot has not hit yet and the game is not over. / [RU] Существующий комментарий «Check for collisions» выше: проверять попадание в вертолёт только если этот выстрел ещё не попал и игра не окончена.
	if ( !bearHitTarget && !gameOver ) {
		// [EN] Local variable: center point of the bear sprite in GUI coordinates for collision tests. / [RU] Локальная переменная: центр спрайта медведя в координатах GUI для проверки столкновений.
		idVec2 bearCenter;
		// [EN] Local flag: true if the bear center is inside the helicopter hit rectangle. / [RU] Локальный флаг: true, если центр медведя внутри прямоугольника попадания вертолёта.
		bool	collision = false;

		// [EN] Bear center X = left edge + half width. / [RU] Центр медведя X = левый край + половина ширины.
		bearCenter.x = bear->position.x + bear->width/2;
		// [EN] Bear center Y = top edge + half height. / [RU] Центр медведя Y = верхний край + половина высоты.
		bearCenter.y = bear->position.y + bear->height/2;

		// [EN] Horizontal hit test against the helicopter: its hit zone spans x+16 .. x+width-29 (an inset inside the 64-px sprite). / [RU] Проверка по горизонтали: зона попадания вертолёта от x+16 до x+width-29 (внутренний прямоугольник спрайта 64 px).
		if ( bearCenter.x > (helicopter->position.x + 16) && bearCenter.x < (helicopter->position.x + helicopter->width - 29) ) {
			// [EN] Vertical hit test: hit zone spans y+12 .. y+height-7 (inset inside the sprite). / [RU] Проверка по вертикали: зона попадания от y+12 до y+height-7 (внутренний прямоугольник спрайта).
			if ( bearCenter.y > (helicopter->position.y + 12) && bearCenter.y < (helicopter->position.y + helicopter->height - 7) ) {
				// [EN] Center is inside both ranges: mark a collision. / [RU] Центр внутри обоих диапазонов: отметить столкновение.
				collision = true;
			}
		}

		// [EN] If the bear hit the helicopter, apply the hit consequences below. / [RU] Если медведь попал в вертолёт, применить последствия попадания ниже.
		if ( collision ) {
			// balloons pop and bear tumbles to ground
			// [EN] Existing comment "balloons pop and bear tumbles to ground" above: show the broken helicopter texture. / [RU] Существующий комментарий «balloons pop and bear tumbles to ground» выше: включить текстуру сломанного вертолёта.
			helicopter->SetMaterial( "game/bearshoot/helicopter_broken" );
			// [EN] Make the helicopter fall downward at 230 GUI units/second (positive y is down). / [RU] Заставить вертолёт падать вниз со скоростью 230 единиц GUI/с (положительный y вниз).
			helicopter->velocity.y = 230.f;
			// [EN] Make the goal/balloons sprite fall together with the helicopter at the same speed. / [RU] Заставить спрайт мишени/шариков падать вместе с вертолётом с той же скоростью.
			goal->velocity.y = 230.f;
			// [EN] Play balloon-pop sound directly through the session sound world (default channel). / [RU] Проиграть звук лопнувшего шарика напрямую через звуковой мир сессии (канал по умолчанию).
			session->sw->PlayShaderDirectly( "arcade_balloonpop" );

			// [EN] Hide the bear immediately after the hit (the player sees balloons pop while the bear disappears). / [RU] Сразу скрыть медведя после попадания (игрок видит лопнувшие шарики, а медведь исчезает).
			bear->SetVisible( false );
			// [EN] Only if the bear was moving right, reflect horizontal velocity (left-moving bears keep their direction). / [RU] Только если медведь летел вправо, отразить горизонтальную скорость (летящие влево сохраняют направление).
			if ( bear->velocity.x > 0 ) {
				// [EN] Flip horizontal velocity to the left. / [RU] Инвертировать горизонтальную скорость влево.
				bear->velocity.x *= -1.f;
			}
			// [EN] Dampen the whole bear velocity to 66.6% (tumble/energy loss after hit). / [RU] Уменьшить всю скорость медведя до 66.6% (кувырок/потеря энергии после попадания).
			bear->velocity *= 0.666f;
			// [EN] Mark that the current shot hit the target (prevents double hits/scoring until next fire). / [RU] Отметить, что текущий выстрел попал (защищает от двойного попадания/счёта до следующего выстрела).
			bearHitTarget = true;
			// [EN] Request one score update (processed later in UpdateGame via UpdateScore). / [RU] Запросить обновление счёта (обрабатывается позже в UpdateGame через UpdateScore).
			updateScore = true;
			// [EN] Mark that shrinking animation should start for this bear. / [RU] Отметить, что для этого медведя нужно запустить анимацию сжатия.
			startShrink = true;
		}
	}

	// Check for ground collision
	// [EN] Existing comment "Check for ground collision" above: ground is the line y = 380 GUI units. / [RU] Существующий комментарий «Check for ground collision» выше: земля — линия y = 380 единиц GUI.
	if ( bear->position.y > 380 ) {
		// [EN] Clamp the bear on the ground line. / [RU] Прижать медведя к линии земли.
		bear->position.y = 380;

		// [EN] If speed is below 25 GUI units/s, the bear has essentially stopped. / [RU] Если скорость ниже 25 единиц GUI/с, медведь фактически остановился.
		if ( bear->velocity.Length() < 25 ) {
			// [EN] Settle the bear: zero its velocity so it stays on the ground. / [RU] Успокоить медведя: обнулить скорость, чтобы он лежал на земле.
			bear->velocity.Zero();
		} else {
			// [EN] Otherwise the bear bounces: request shrink (started below via startShrink). / [RU] Иначе медведь отскакивает: запросить сжатие (запускается ниже через startShrink).
			startShrink = true;

			// [EN] Bounce upward by flipping vertical velocity. / [RU] Отскок вверх: инвертировать вертикальную скорость.
			bear->velocity.y *= -1.f;
			// [EN] Halve total bounce velocity (loss of energy on ground impact). / [RU] Уменьшить всю скорость отскока вдвое (потеря энергии при ударе о землю).
			bear->velocity *= 0.5f;

			// [EN] Only if bearScale is non-zero (bear not already finished/zero size): play the pop/bounce sound. / [RU] Только если bearScale ненулевой (медведь ещё не завершил сжатие/не нулевого размера): проиграть звук отскока/лопания.
			if ( bearScale ) {
				// [EN] Play balloon-pop sound on ground bounce. / [RU] Проиграть звук лопнувшего шарика при отскоке от земли.
				session->sw->PlayShaderDirectly( "arcade_balloonpop" );
			}
		}
	}

	// Bear rotation is based on velocity
	// [EN] Existing comment "Bear rotation is based on velocity" above: local variable angle in degrees computed from velocity. / [RU] Существующий комментарий «Bear rotation is based on velocity» выше: локальная переменная angle в градусах, вычисляемая по скорости.
	float angle;
	// [EN] Local normalized direction vector of the bear's current velocity. / [RU] Локальный нормализованный вектор направления текущей скорости медведя.
	idVec2 dir;

	// [EN] Copy current velocity as the direction vector. / [RU] Скопировать текущую скорость как вектор направления.
	dir = bear->velocity;
	// [EN] Normalize direction; with zero velocity the original fast-normalize behavior is kept. / [RU] Нормализовать направление; при нулевой скорости сохраняется оригинальное поведение быстрой нормализации.
	dir.NormalizeFast();

	// [EN] Angle = atan2(dir.x, dir.y) converted from radians to degrees. / [RU] Угол = atan2(dir.x, dir.y), переведённый из радиан в градусы.
	angle = RAD2DEG( atan2( dir.x, dir.y ) );
	// [EN] Sprite rotation = angle - 90 degrees to align the bear texture with the velocity direction. / [RU] Поворот спрайта = angle - 90 градусов, чтобы текстура медведя совпала с направлением скорости.
	bear->rotation = angle - 90;

	// Update Bear scale
	// [EN] Existing comment "Update Bear scale" above: if the bear flies beyond x = 650 (leaves the screen to the right), start shrinking. / [RU] Существующий комментарий «Update Bear scale» выше: если медведь улетел за x = 650 (вправо за экран), начать сжатие.
	if ( bear->position.x > 650 ) {
		// [EN] Request shrink animation due to leaving the screen. / [RU] Запросить анимацию сжатия из-за ухода за экран.
		startShrink = true;
	}

	// [EN] Begin shrinking only once per bear: not already shrinking, bearScale truthy, and a shrink reason was set this frame. / [RU] Начинать сжатие один раз на медведя: ещё не сжимается, bearScale ненулевой, и в этом кадре была причина для сжатия.
	if ( !bearIsShrinking && bearScale && startShrink ) {
		// [EN] Remember current GUI time in ms as the shrink start timestamp. / [RU] Запомнить текущее время GUI в мс как время начала сжатия.
		bearShrinkStartTime = time;
		// [EN] Mark shrink animation as active. / [RU] Отметить анимацию сжатия активной.
		bearIsShrinking = true;
	}

	// [EN] While shrinking, recompute and apply the bear size every frame. / [RU] Пока идёт сжатие, каждый кадр пересчитывать и применять размер медведя.
	if ( bearIsShrinking ) {
		// [EN] On a hit the shrink lasts BEAR_SHRINK_TIME (2000 ms); otherwise 750 ms. / [RU] При попадании сжатие длится BEAR_SHRINK_TIME (2000 мс); иначе 750 мс.
		if ( bearHitTarget ) {
			// [EN] Normalized hit shrink factor 1 - elapsed/2000 (can go negative on the frame it completes). / [RU] Нормированный коэффициент сжатия при попадании 1 - прошло/2000 (может стать отрицательным на завершающем кадре).
			bearScale = 1 - ( (float)(time - bearShrinkStartTime) / BEAR_SHRINK_TIME );
		} else {
			// [EN] Miss shrink factor 1 - elapsed/750. / [RU] Коэффициент сжатия при промахе 1 - прошло/750.
			bearScale = 1 - ( (float)(time - bearShrinkStartTime) / 750 );
		}
		// [EN] Convert the 0..1 factor into GUI pixel size (multiplied by 24); original code overwrites bearScale with this value. / [RU] Преобразовать коэффициент 0..1 в размер в пикселях GUI (умножение на 24); оригинал перезаписывает bearScale этим значением.
		bearScale *= BEAR_SIZE;
		// [EN] Apply the computed pixel size to the bear sprite (also its drawn size; hidden bear still changes size). / [RU] Применить вычисленный размер к спрайту медведя (также размер отрисовки; скрытый медведь всё равно меняет размер).
		bear->SetSize( bearScale, bearScale );

		// [EN] Negative size means the shrink factor has passed zero: animation finished. / [RU] Отрицательный размер означает, что коэффициент сжатия прошёл ноль: анимация завершена.
		if ( bearScale < 0 ) {
			// [EN] Notify the GUI (named event) to re-enable the Fire button so the player can shoot again. / [RU] Уведомить GUI (именованным событием) о включении кнопки Fire, чтобы игрок мог снова стрелять.
			gui->HandleNamedEvent( "EnableFireButton" );
			// [EN] Stop the shrink animation. / [RU] Остановить анимацию сжатия.
			bearIsShrinking = false;
			// [EN] Clamp stored scale to 0 (bear is gone for this shot). / [RU] Зафиксировать масштаб 0 (медведь исчез для этого выстрела).
			bearScale = 0.f;

			// [EN] After a successful hit, restore the target pair for the next shot; after a miss the target was never changed. / [RU] После успешного попадания восстановить пару мишеней для следующего выстрела; после промаха мишени не менялись.
			if ( bearHitTarget ) {
				// [EN] Restore the normal (alive) goal/balloons texture. / [RU] Вернуть обычную (живую) текстуру мишени/шариков.
				goal->SetMaterial( "game/bearshoot/goal" );
				// [EN] Reset goal x to 550. / [RU] Сбросить X мишени на 550.
				goal->position.x = 550;
				// [EN] Reset goal y to 164. / [RU] Сбросить Y мишени на 164.
				goal->position.y = 164;
				// [EN] Clear any goal velocity from the fall. / [RU] Очистить скорость мишени от падения.
				goal->velocity.Zero();
				// [EN] Give the goal a vertical speed for the new level: (currentLevel-1)*30 down (positive y); level 1 = 0. / [RU] Задать мишени вертикальную скорость нового уровня: (currentLevel-1)*30 вниз (положительный y); уровень 1 = 0.
				goal->velocity.y = (currentLevel-1) * 30;
				// [EN] Start fully transparent; fadeIn below will raise alpha over about 1 second. / [RU] Начать полностью прозрачной; fadeIn ниже поднимет альфу примерно за 1 секунду.
				goal->entColor.w = 0.f;
				// [EN] Animate alpha from 0 to 1 for the goal. / [RU] Анимировать альфу мишени от 0 к 1.
				goal->fadeIn = true;
				// [EN] Ensure fade-out is off while appearing. / [RU] Убедиться, что исчезновение выключено во время появления.
				goal->fadeOut = false;

				// [EN] Show the helicopter again for the next shot. / [RU] Снова показать вертолёт для следующего выстрела.
				helicopter->SetVisible( true );
				// [EN] Restore the intact helicopter texture (undo helicopter_broken). / [RU] Вернуть целую текстуру вертолёта (отменить helicopter_broken).
				helicopter->SetMaterial( "game/bearshoot/helicopter" );
				// [EN] Reset helicopter x to 550. / [RU] Сбросить X вертолёта на 550.
				helicopter->position.x = 550;
				// [EN] Reset helicopter y to 100. / [RU] Сбросить Y вертолёта на 100.
				helicopter->position.y = 100;
				// [EN] Clear old fall velocity. / [RU] Очистить старую скорость падения.
				helicopter->velocity.Zero();
				// [EN] Match the goal's new level speed on the helicopter so they move together. / [RU] Задать вертолёту ту же скорость нового уровня, что и у мишени, чтобы они двигались вместе.
				helicopter->velocity.y = goal->velocity.y;
				// [EN] Start helicopter fully transparent as well. / [RU] Начать вертолёт тоже полностью прозрачным.
				helicopter->entColor.w = 0.f;
				// [EN] Fade the helicopter in. / [RU] Плавно показать вертолёт.
				helicopter->fadeIn = true;
				// [EN] Ensure helicopter fade-out is off. / [RU] Убедиться, что исчезновение вертолёта выключено.
				helicopter->fadeOut = false;
			}
		}
	}
}

/*
=============================
idGameBearShootWindow::UpdateHelicopter
=============================
*/
/*
====================
[EN] idGameBearShootWindow::UpdateHelicopter: moves the target group and handles
     the post-hit fall. If the bear hit and is still shrinking: once the
     falling helicopter has vertical speed and its y passed 264, stop both
     helicopter and goal vertical speeds, hide the helicopter, switch the goal
     to the dead texture, play the bear-groan sound on channel 1 and set
     fadeOut on both (note: helicopter was just hidden, so only the goal's
     fade-out actually animates while it fades in place). Otherwise, on levels
     above 1, patrol the helicopter vertically: with speed (currentLevel-1)*30,
     move up when its y > 240 and down when y < 30 (inside 30..240 keep current
     velocity). At level 1 the target does not patrol. Affects only the
     mini-game target's motion/appearance.
[RU] idGameBearShootWindow::UpdateHelicopter: двигает группу мишеней и обрабатывает
     падение после попадания. Если медведь попал и ещё сжимается: как только у
     падающего вертолёта есть вертикальная скорость и его y стал больше 264,
     остановить вертикальные скорости вертолёта и мишени, скрыть вертолёт,
     переключить мишень на мёртвую текстуру, проиграть стон медведя в канал 1 и
     включить fadeOut обоим (примечание: вертолёт только что скрыт, поэтому
     реально анимируется лишь исчезновение мишени на месте). Иначе на уровнях
     выше 1 вертолёт патрулирует по вертикали: со скоростью (currentLevel-1)*30
     вверх при y > 240 и вниз при y < 30 (в диапазоне 30..240 сохраняется
     текущая скорость). На уровне 1 мишень не патрулирует. Влияет только на
     движение/вид мишени мини-игры.
====================
*/
void idGameBearShootWindow::UpdateHelicopter() {

	// [EN] Branch for the hit sequence while the bear shrink animation is running. / [RU] Ветка сценария попадания, пока идёт анимация сжатия медведя.
	if ( bearHitTarget && bearIsShrinking ) {
		// [EN] Once the helicopter is falling (nonzero vertical speed) and has dropped below y = 264, finish the fall. / [RU] Как только вертолёт падает (ненулевая вертикальная скорость) и опустился ниже y = 264, завершить падение.
		if ( helicopter->velocity.y != 0 && helicopter->position.y > 264 ) {
			// [EN] Stop helicopter vertical movement. / [RU] Остановить вертикальное движение вертолёта.
			helicopter->velocity.y = 0;
			// [EN] Stop goal vertical movement too. / [RU] Остановить вертикальное движение мишени тоже.
			goal->velocity.y = 0;

			// [EN] Hide the broken helicopter; the dead goal remains to fade out. / [RU] Скрыть сломанный вертолёт; мёртвая мишень остаётся исчезать.
			helicopter->SetVisible( false );
			// [EN] Swap the goal/balloons texture to dead goal (game/bearshoot/goal_dead). / [RU] Сменить текстуру мишени/шариков на мёртвую (game/bearshoot/goal_dead).
			goal->SetMaterial( "game/bearshoot/goal_dead" );
			// [EN] Play bear groan on sound channel 1 (channel argument lets this sound be managed separately). / [RU] Проиграть стон медведя в звуковой канал 1 (аргумент канала позволяет управлять звуком отдельно).
			session->sw->PlayShaderDirectly( "arcade_beargroan", 1 );

			// [EN] Request helicopter fade-out flag. / [RU] Запросить флаг исчезновения вертолёта.
			helicopter->fadeOut = true;
			// [EN] Request goal fade-out so the dead target disappears smoothly. / [RU] Запросить исчезновение мишени, чтобы мёртвая цель плавно пропала.
			goal->fadeOut = true;
		}
	// [EN] Not in the hit sequence: only levels above 1 have moving target (level 1 speed is zero). / [RU] Не в сценарии попадания: движущаяся мишень только на уровнях выше 1 (на уровне 1 скорость нулевая).
	} else if ( currentLevel > 1 ) {
		// [EN] Local variable: integer helicopter Y position used for patrol thresholds (fraction truncated). / [RU] Локальная переменная: целая позиция Y вертолёта для порогов патрулирования (дробная часть отбрасывается).
		int height = helicopter->position.y;
		// [EN] Local variable: patrol speed = (level-1)*30 GUI units per second. / [RU] Локальная переменная: скорость патрулирования = (уровень-1)*30 единиц GUI в секунду.
		float speed = (currentLevel-1) * 30;

		// [EN] If the target fell below y = 240 (hit the lower limit), reverse it to move up. / [RU] Если мишень опустилась ниже y = 240 (достигла нижнего предела), развернуть её вверх.
		if ( height > 240 ) {
			// [EN] Move helicopter up at patrol speed (negative y = up). / [RU] Двигать вертолёт вверх со скоростью патруля (отрицательный y = вверх).
			helicopter->velocity.y = -speed;
			// [EN] Move goal together with helicopter. / [RU] Двигать мишень вместе с вертолётом.
			goal->velocity.y = -speed;
		// [EN] If target rose above y = 30, bounce it downward. / [RU] Если мишень поднялась выше y = 30, направить её вниз.
		} else if ( height < 30 ) {
			// [EN] Move helicopter down at patrol speed. / [RU] Двигать вертолёт вниз со скоростью патруля.
			helicopter->velocity.y = speed;
			// [EN] Move goal down with the helicopter. / [RU] Двигать мишень вниз вместе с вертолётом.
			goal->velocity.y = speed;
		}
	}
}

/*
=============================
idGameBearShootWindow::UpdateButtons
=============================
*/
/*
====================
[EN] idGameBearShootWindow::UpdateButtons: processes one pending Fire press. If
     the GUI sets onFire, it emits "DisableFireButton" (GUI hides/disables the
     button), plays the turret shot sound, shows the bear at full size, computes
     a launch direction from turretAngle: vec.x = cos(angle) boosted 18% toward
     1, vec.y = -sin(angle) (up); reads launch force into turretForce from the
     bearTurretForce cvar; places the bear near the muzzle (80 + 96*vec.x, 334 +
     96*vec.y) with velocity vec * turretForce; places the muzzle flash slightly
     offset (55 + 96*vec.x, 310 + 100*vec.y), shows it with alpha 1, rotation =
     turretAngle and fadeOut; clears bearHitTarget for the new shot and resets
     onFire to false so one press gives one shot. Affects only the arcade
     mini-game and its sounds; the launch vector is not normalized (x is
     intentionally biased). The Fire button is re-enabled later by
     EnableFireButton when the shrink animation finishes.
[RU] idGameBearShootWindow::UpdateButtons: обрабатывает одно нажатие Fire. Если
     GUI выставил onFire, отправляет событие "DisableFireButton" (GUI скрывает/
     блокирует кнопку), проигрывает звук выстрела турели, показывает медведя
     полного размера, вычисляет направление запуска из turretAngle:
     vec.x = cos(угла) с усилением на 18% к 1, vec.y = -sin(угла) (вверх);
     читает силу запуска в turretForce из cvar bearTurretForce; ставит медведя
     у дула (80 + 96*vec.x, 334 + 96*vec.y) со скоростью vec * turretForce;
     ставит вспышку чуть со смещением (55 + 96*vec.x, 310 + 100*vec.y),
     показывает её с альфой 1, поворотом = turretAngle и fadeOut; сбрасывает
     bearHitTarget для нового выстрела и onFire в false, чтобы одно нажатие
     давало один выстрел. Влияет только на мини-игру и её звуки; вектор запуска
     не нормализован (x намеренно смещён). Кнопка Fire снова включается позже
     событием EnableFireButton при завершении сжатия.
====================
*/
void idGameBearShootWindow::UpdateButtons() {

	// [EN] Only act when the GUI requested a shot via the onFire flag. / [RU] Действовать только когда GUI запросил выстрел через флаг onFire.
	if ( onFire ) {
		// [EN] Local 2D vector: normalized-ish launch direction derived from turretAngle (x biased toward 1, y up). / [RU] Локальный 2D-вектор: направление запуска из turretAngle (x смещён к 1, y вверх).
		idVec2 vec;

		// [EN] Named GUI event telling scripts to disable/hide the Fire button while the shot/shrink is in progress. / [RU] Именованное событие GUI: скрипты отключают/скрывают кнопку Fire, пока идёт выстрел/сжатие.
		gui->HandleNamedEvent( "DisableFireButton" );
		// [EN] Play the turret firing sound (arcade_sargeshoot) through the session sound world. / [RU] Проиграть звук выстрела турели (arcade_sargeshoot) через звуковой мир сессии.
		session->sw->PlayShaderDirectly( "arcade_sargeshoot" );

		// [EN] Make the bear visible for the new flight. / [RU] Показать медведя для нового полёта.
		bear->SetVisible( true );
		// [EN] Reset bear scale flag to full (1). / [RU] Сбросить масштаб медведя на полный (1).
		bearScale = 1.f;
		// [EN] Restore the bear sprite to its full BEAR_SIZE x BEAR_SIZE (24x24) before launch. / [RU] Вернуть спрайту медведя полный размер BEAR_SIZE x BEAR_SIZE (24x24) перед запуском.
		bear->SetSize( BEAR_SIZE, BEAR_SIZE );

		// [EN] Launch direction X = cos(turret angle) (turretAngle in degrees converted to radians). / [RU] Направление запуска X = cos(угла турели) (turretAngle в градусах переводится в радианы).
		vec.x = idMath::Cos( DEG2RAD(turretAngle) );
		// [EN] Bias X toward 1 by 18% of the missing amount: (1 - cos) * 0.18, making shots flatter/more horizontal (vector no longer unit length). / [RU] Сместить X к 1 на 18% недостающей величины: (1 - cos) * 0.18, делая выстрелы более пологими/горизонтальными (вектор перестаёт быть единичным).
		vec.x += ( 1 - vec.x ) * 0.18f;
		// [EN] Launch direction Y = -sin(angle): negative screen Y points upward. / [RU] Направление запуска Y = -sin(угла): отрицательный Y экрана направлен вверх.
		vec.y = -idMath::Sin( DEG2RAD(turretAngle) );

		// [EN] Read launch force from the global bearTurretForce cvar into the window's turretForce field. / [RU] Прочитать силу запуска из глобальной cvar bearTurretForce в поле turretForce окна.
		turretForce = bearTurretForce.GetFloat();

		// [EN] Place bear X at 80 + 96*vec.x (near the turret muzzle shifted along launch direction). / [RU] Поставить X медведя в 80 + 96*vec.x (у дула турели, смещённого по направлению запуска).
		bear->position.x = 80 + ( 96 * vec.x );
		// [EN] Place bear Y at 334 + 96*vec.y. / [RU] Поставить Y медведя в 334 + 96*vec.y.
		bear->position.y = 334 + ( 96 * vec.y );
		// [EN] Initial horizontal velocity = direction X * turretForce. / [RU] Начальная горизонтальная скорость = направление X * turretForce.
		bear->velocity.x = vec.x * turretForce;
		// [EN] Initial vertical velocity = direction Y * turretForce. / [RU] Начальная вертикальная скорость = направление Y * turretForce.
		bear->velocity.y = vec.y * turretForce;

		// [EN] Place muzzle-flash X at 55 + 96*vec.x (slightly behind/left of the bear). / [RU] Поставить X вспышки в 55 + 96*vec.x (чуть позади/левее медведя).
		gunblast->position.x = 55 + ( 96 * vec.x );
		// [EN] Place muzzle-flash Y at 310 + 100*vec.y. / [RU] Поставить Y вспышки в 310 + 100*vec.y.
		gunblast->position.y = 310 + ( 100 * vec.y );
		// [EN] Show the muzzle flash. / [RU] Показать вспышку выстрела.
		gunblast->SetVisible( true );
		// [EN] Reset muzzle-flash alpha to fully opaque 1.0. / [RU] Сбросить альфу вспышки на полностью непрозрачную 1.0.
		gunblast->entColor.w = 1.f;
		// [EN] Rotate the muzzle flash to the turret aiming angle (degrees). / [RU] Повернуть вспышку на угол прицеливания турели (градусы).
		gunblast->rotation = turretAngle;
		// [EN] Enable fade-out so BSEntity::Update quickly lowers the flash alpha to 0 after firing. / [RU] Включить исчезновение, чтобы BSEntity::Update быстро опустила альфу вспышки к 0 после выстрела.
		gunblast->fadeOut = true;

		// [EN] New shot has not hit yet; allows collision scoring again. / [RU] Новый выстрел ещё не попал; снова разрешает проверку столкновения и начисление.
		bearHitTarget = false;

		// [EN] Consume the Fire request so the same press does not spawn another bear next frame. / [RU] Погасить запрос Fire, чтобы одно нажатие не создавало нового медведя на следующем кадре.
		onFire = false;
	}
}

/*
=============================
idGameBearShootWindow::UpdateScore
=============================
*/
/*
====================
[EN] idGameBearShootWindow::UpdateScore: reports the score/level after a shot or
     timeout. If gameOver is already true, it fires the "GameOver" named GUI
     event and returns without changing score/level (this is what happens when
     the countdown expired and set updateScore). Otherwise it increments
     goalsHit (successful hits), writes the "player_score" GUI state string,
     and every 5th hit (goalsHit % 5 == 0) raises currentLevel, writes
     "current_level", plays arcade_levelcomplete1 on sound channel 3 and adds
     30 seconds to the countdown. Affects only the arcade mini-game's GUI
     state/sounds and timer.
[RU] idGameBearShootWindow::UpdateScore: сообщает счёт/уровень после выстрела или
     таймаута. Если gameOver уже true, отправляет именованное событие GUI
     "GameOver" и выходит, не меняя счёт/уровень (так происходит, когда таймер
     истёк и выставил updateScore). Иначе увеличивает goalsHit (успешные
     попадания), пишет строку состояния GUI "player_score", а каждый 5-й хит
     (goalsHit % 5 == 0) повышает currentLevel, пишет "current_level",
     проигрывает arcade_levelcomplete1 в звуковой канал 3 и добавляет 30 секунд
     к таймеру. Влияет только на состояние/звуки GUI мини-игры и таймер.
====================
*/
void idGameBearShootWindow::UpdateScore() {

	// [EN] If the game is already over, report Game Over instead of scoring (timeout path). / [RU] Если игра уже окончена, сообщить Game Over вместо начисления счёта (путь истечения таймера).
	if ( gameOver ) {
		// [EN] Fire the "GameOver" named event so the .gui shows the Game Over screen/buttons. / [RU] Отправить именованное событие "GameOver", чтобы .gui показал экран/кнопки конца игры.
		gui->HandleNamedEvent( "GameOver" );
		// [EN] Stop processing score after firing Game Over. / [RU] Прекратить обработку счёта после отправки Game Over.
		return;
	}

	// [EN] Count one more successful hit. / [RU] Учесть ещё одно успешное попадание.
	goalsHit++;
	// [EN] Publish the score as GUI state string "player_score" (formatted decimal). / [RU] Опубликовать счёт в строке состояния GUI "player_score" (десятичный формат).
	gui->SetStateString( "player_score", va("%i", goalsHit ) );

	// Check for level progression
	// [EN] Existing comment "Check for level progression" above: after every multiple of 5 hits advance the level. / [RU] Существующий комментарий «Check for level progression» выше: после каждых 5 попаданий повышать уровень.
	if ( !(goalsHit % 5) ) {
		// [EN] Increase difficulty level for the next target phase. / [RU] Повысить уровень сложности для следующей фазы мишени.
		currentLevel++;
		// [EN] Publish new level in GUI state string "current_level". / [RU] Опубликовать новый уровень в строке состояния GUI "current_level".
		gui->SetStateString( "current_level", va("%i", currentLevel ) );
		// [EN] Play level-complete fanfare on sound channel 3. / [RU] Проиграть фанфары завершения уровня в звуковой канал 3.
		session->sw->PlayShaderDirectly( "arcade_levelcomplete1", 3 );

		// [EN] Reward the player with 30 extra seconds (clamped later in UpdateGame). / [RU] Наградить игрока 30 дополнительными секундами (ограничиваются позже в UpdateGame).
		timeRemaining += 30;
	}
}

/*
=============================
idGameBearShootWindow::UpdateGame
=============================
*/
/*
====================
[EN] idGameBearShootWindow::UpdateGame: main per-frame tick of the arcade,
     called from Draw before rendering. Top-level flow:
       - onNewGame: ResetGameState(), put goal and helicopter back at their
         start positions with zero velocity, hide the bear, reset the
         bearTurretAngle/Force cvars and set gamerunning = true. (Original
         quirk: sprite textures/visibility/alpha/fade flags are not all reset
         here; e.g. starting a new game while the target is in its hit/fall
         animation can leave the helicopter hidden/dead-textured until the
         next hit respawn, because targets are normally restored by the shrink
         finish code.)
       - onContinue: clear gameOver, restore 60 s on the clock, consume flag.
       - while gamerunning: create a local idRandom seeded with current GUI
         time, run UpdateButtons (one shot), UpdateBear, UpdateHelicopter,
         occasionally (when windUpdateTime < current_time) randomize wind with
         magnitude 25..100 and update the wind arrow width/rotation/position and
         next change time (+7..12 s), copy bearTurretAngle into turretAngle and
         rotate the turret, call Update(timeSlice) on every entity, decrement
         and clamp the countdown and publish "time_remaining"; at zero set
         gameOver and request UpdateScore, then run UpdateScore when
         updateScore is set and clear the flag. Note that UpdateScore checks
         gameOver first, so the timeout path fires the GameOver event rather
         than adding score. Affects only the mini-game GUI logic, state
         strings and sounds, never the main 3D game world.
[RU] idGameBearShootWindow::UpdateGame: главный покадровый тик аркады,
     вызываемый из Draw перед отрисовкой. Верхний уровень:
       - onNewGame: ResetGameState(), вернуть мишень и вертолёт на стартовые
         позиции с нулевой скоростью, скрыть медведя, сбросить cvar
         bearTurretAngle/Force и выставить gamerunning = true. (Особенность
         оригинала: не все текстуры/видимость/альфа/флаги затухания спрайтов
         сбрасываются здесь; например, новая игра во время анимации
         попадания/падения может оставить вертолёт скрытым/с мёртвой текстурой
         до следующего попадания, т.к. обычно мишени восстанавливаются в конце
         сжатия.)
       - onContinue: сбросить gameOver, вернуть 60 с на таймере, погасить флаг.
       - пока gamerunning: создать локальный idRandom с seed из текущего
         времени GUI, выполнить UpdateButtons (один выстрел), UpdateBear,
         UpdateHelicopter, иногда (когда windUpdateTime < current_time)
         рандомизировать ветер величиной 25..100 и обновить ширину/поворот/
         позицию стрелки и время следующей смены (+7..12 с), скопировать
         bearTurretAngle в turretAngle и повернуть турель, вызвать
         Update(timeSlice) у всех сущностей, уменьшить и ограничить таймер,
         опубликовать "time_remaining"; при нуле выставить gameOver и запросить
         UpdateScore, затем выполнить UpdateScore при updateScore и сбросить
         флаг. Важно: UpdateScore сначала проверяет gameOver, поэтому путь
         таймаута вызывает событие GameOver, а не начисляет счёт. Влияет
         только на логику GUI мини-игры, строки состояния и звуки, но не на
         основной 3D-мир.
====================
*/
void idGameBearShootWindow::UpdateGame() {
	// [EN] Local loop counter i for updating all sprites in entities. / [RU] Локальный счётчик цикла i для обновления всех спрайтов в entities.
	int i;

	// [EN] New Game request from the GUI: perform a full reset of the mini-game. / [RU] Запрос новой игры из GUI: выполнить полный сброс мини-игры.
	if ( onNewGame ) {
		// [EN] Reset gameplay variables/flags (also clears onNewGame so this block runs once per request). / [RU] Сбросить игровые переменные/флаги (также очищает onNewGame, чтобы блок выполнился один раз на запрос).
		ResetGameState();

		// [EN] Put the goal/balloons back at x = 550. / [RU] Вернуть мишень/шарики в x = 550.
		goal->position.x = 550;
		// [EN] Put the goal back at y = 164. / [RU] Вернуть мишень в y = 164.
		goal->position.y = 164;
		// [EN] Stop any goal motion. / [RU] Остановить любое движение мишени.
		goal->velocity.Zero();
		// [EN] Put the helicopter back at x = 550. / [RU] Вернуть вертолёт в x = 550.
		helicopter->position.x = 550;
		// [EN] Put the helicopter back at y = 100. / [RU] Вернуть вертолёт в y = 100.
		helicopter->position.y = 100;
		// [EN] Stop any helicopter motion. / [RU] Остановить любое движение вертолёта.
		helicopter->velocity.Zero();
		// [EN] Hide the bear until the first Fire of the new game. / [RU] Скрыть медведя до первого Fire в новой игре.
		bear->SetVisible( false );

		// [EN] Reset the global bearTurretAngle cvar to 0 degrees (the GUI aim script reads/writes it). / [RU] Сбросить глобальную cvar bearTurretAngle в 0 градусов (скрипт прицеливания GUI читает/пишет её).
		bearTurretAngle.SetFloat( 0.f );
		// [EN] Reset the global bearTurretForce cvar to default 200. / [RU] Сбросить глобальную cvar bearTurretForce к значению по умолчанию 200.
		bearTurretForce.SetFloat( 200.f );

		// [EN] Start the mini-game simulation loop. / [RU] Запустить цикл симуляции мини-игры.
		gamerunning = true;
	}
	// [EN] Continue request after Game Over: resume the timer without resetting score/level. / [RU] Запрос продолжения после Game Over: возобновить таймер без сброса счёта/уровня.
	if ( onContinue ) {
		// [EN] Leave Game Over state so collisions/scoring work again. / [RU] Выйти из состояния Game Over, чтобы снова работали столкновения/счёт.
		gameOver = false;
		// [EN] Restore the countdown to 60 seconds (Continue gives a fresh timer, not a new score). / [RU] Вернуть таймер к 60 секундам (Continue даёт новый таймер, а не новый счёт).
		timeRemaining = 60.f;

		// [EN] Consume onContinue flag so it does not restore the timer every frame. / [RU] Погасить флаг onContinue, чтобы он не возвращал таймер каждый кадр.
		onContinue = false;
	}

	// [EN] Run the game simulation only while gamerunning is true. / [RU] Выполнять симуляцию игры только пока gamerunning равен true.
	if(gamerunning == true) {
		// [EN] Local variable: current GUI time in milliseconds (used for wind timing and random seed). / [RU] Локальная переменная: текущее время GUI в миллисекундах (для тайминга ветра и seed генератора).
		int current_time = gui->GetTime();
		// [EN] Local random generator seeded with current GUI time (recreated per frame; used for wind force and interval). / [RU] Локальный генератор случайных чисел с seed из текущего времени GUI (создаётся каждый кадр; для силы и интервала ветра).
		idRandom rnd( current_time );

		// Check for button presses
		// [EN] Existing comment "Check for button presses" above: process the Fire button trigger (launch a bear if onFire is set). / [RU] Существующий комментарий «Check for button presses» выше: обработать триггер кнопки Fire (запуск медведя, если выставлен onFire).
		UpdateButtons();

		// [EN] Null-check before bear physics (bear pointer is created in CommonInit). / [RU] Проверка на NULL перед физикой медведя (указатель создаётся в CommonInit).
		if ( bear ) {
			// [EN] Simulate bear gravity, wind, collisions, rotation and shrinking for this frame. / [RU] Симулировать гравитацию, ветер, столкновения, поворот и сжатие медведя за этот кадр.
			UpdateBear();
		}
		// [EN] Null-check both target sprites before helicopter logic. / [RU] Проверка на NULL обоих спрайтов мишени перед логикой вертолёта.
		if ( helicopter && goal ) {
			// [EN] Move target/helicopter: post-hit fall or higher-level vertical patrol. / [RU] Двигать мишень/вертолёт: падение после попадания или вертикальное патрулирование на высоких уровнях.
			UpdateHelicopter();
		}

		// Update Wind
		// [EN] Existing comment "Update Wind" above: time to pick a new random wind? / [RU] Существующий комментарий «Update Wind» выше: пора выбрать новый случайный ветер?
		if ( windUpdateTime < current_time ) {
			// [EN] Local variable: fractional strength scale (|windForce| / MAX_WINDFORCE). / [RU] Локальная переменная: дробный масштаб силы (|windForce| / MAX_WINDFORCE).
			float	scale;
			// [EN] Local variable: wind arrow pixel width proportional to wind strength. / [RU] Локальная переменная: ширина стрелки ветра в пикселях, пропорциональная силе ветра.
			int		width;

			// [EN] Random base wind in [-75, 75] (CRandomFloat returns -1..1 times 75% of max force). / [RU] Случайный базовый ветер в [-75, 75] (CRandomFloat даёт -1..1, умноженное на 75% максимума).
			windForce = rnd.CRandomFloat() * ( MAX_WINDFORCE * 0.75f );
			// [EN] Positive base wind: push further right with an extra 25% force, giving 25..100. / [RU] Положительный базовый ветер: усилить вправо ещё на 25%, получая 25..100.
			if (windForce > 0) {
				// [EN] Add MAX_WINDFORCE * 0.25 (25) to positive wind so minimum positive magnitude is >25. / [RU] Прибавить MAX_WINDFORCE * 0.25 (25) к положительному ветру, чтобы минимум был >25.
				windForce += ( MAX_WINDFORCE * 0.25f );
				// [EN] Point the wind arrow to the right (0 degrees rotation). / [RU] Направить стрелку ветра вправо (поворот 0 градусов).
				wind->rotation = 0;
			// [EN] Non-positive base wind (zero or negative): push further left. / [RU] Неположительный базовый ветер (ноль или отрицательный): усилить влево.
			} else {
				// [EN] Subtract 25 from non-positive wind, giving -100..-25 (zero becomes -25). / [RU] Вычесть 25 из неположительного ветра, получая -100..-25 (ноль становится -25).
				windForce -= ( MAX_WINDFORCE * 0.25f );
				// [EN] Point the wind arrow to the left (180 degrees rotation). / [RU] Направить стрелку ветра влево (поворот 180 градусов).
				wind->rotation = 180;
			}

			// [EN] Scale = 1 - (100 - |windForce|)/100, i.e. |windForce| / 100 (0.25..1.0). / [RU] Масштаб = 1 - (100 - |windForce|)/100, то есть |windForce| / 100 (0.25..1.0).
			scale = 1.f - (( MAX_WINDFORCE - idMath::Fabs(windForce) ) / MAX_WINDFORCE);
			// [EN] Arrow width in pixels = 100 * scale = |windForce| (integer truncation; 25..100). / [RU] Ширина стрелки в пикселях = 100 * scale = |windForce| (усечение к int; 25..100).
			width = 100*scale;

			// [EN] Leftward wind: align arrow's right side near x = 501 by shifting its left x left by width-1. / [RU] Ветер влево: выровнять правый край стрелки около x = 501, сдвинув её левый x влево на width-1.
			if ( windForce < 0 ) {
				// [EN] Place the left edge so the arrow ends around x = 501 (width-dependent offset). / [RU] Поставить левый край так, чтобы стрелка заканчивалась около x = 501 (смещение зависит от ширины).
				wind->position.x = 500 - width + 1;
			// [EN] Rightward wind keeps the arrow anchored at x = 500. / [RU] Ветер вправо оставляет стрелку привязанной к x = 500.
			} else {
				// [EN] Anchor rightward arrow's left edge at x = 500. / [RU] Привязать левый край стрелки вправо к x = 500.
				wind->position.x = 500;
			}
			// [EN] Apply computed width and keep height 40 GUI units for the wind indicator. / [RU] Применить вычисленную ширину и оставить высоту 40 единиц GUI для индикатора ветра.
			wind->SetSize( width, 40 );

			// [EN] Schedule next wind change in 7..12 seconds (7000 + RandomInt(5000) ms from current GUI time). / [RU] Запланировать следующую смену ветра через 7..12 секунд (7000 + RandomInt(5000) мс от текущего времени GUI).
			windUpdateTime = current_time + 7000 + rnd.RandomInt(5000);
		}

		// Update turret rotation angle
		// [EN] Existing comment "Update turret rotation angle" above: only if turret sprite exists. / [RU] Существующий комментарий «Update turret rotation angle» выше: только если спрайт турели существует.
		if ( turret ) {
			// [EN] Read the aim angle set by the GUI aim script from cvar bearTurretAngle (degrees). / [RU] Прочитать угол прицеливания, заданный скриптом прицеливания GUI, из cvar bearTurretAngle (градусы).
			turretAngle = bearTurretAngle.GetFloat();
			// [EN] Rotate the turret sprite to the same angle. / [RU] Повернуть спрайт турели на тот же угол.
			turret->rotation = turretAngle;
		}

		// [EN] Advance every sprite (fades, position by velocity, rotation by rotationSpeed) with the fixed step. / [RU] Продвинуть все спрайты (затухание, позицию по скорости, поворот по rotationSpeed) с фиксированным шагом.
		for( i = 0; i < entities.Num(); i++ ) {
			// [EN] Update sprite i; hidden sprites return immediately inside BSEntity::Update. / [RU] Обновить спрайт i; скрытые спрайты сразу выходят внутри BSEntity::Update.
			entities[i]->Update( timeSlice );
		}

		// Update countdown timer
		// [EN] Existing comment "Update countdown timer" above: subtract the fixed 16 ms step from remaining time. / [RU] Существующий комментарий «Update countdown timer» выше: вычесть фиксированный шаг 16 мс из оставшегося времени.
		timeRemaining -= timeSlice;
		// [EN] Clamp the timer to 0..99999 seconds (stops at zero on screen). / [RU] Ограничить таймер диапазоном 0..99999 секунд (на экране останавливается на нуле).
		timeRemaining = idMath::ClampFloat( 0.f, 99999.f, timeRemaining );
		// [EN] Publish remaining time as GUI state string "time_remaining" with one decimal digit. / [RU] Опубликовать оставшееся время в строке состояния GUI "time_remaining" с одним знаком после запятой.
		gui->SetStateString( "time_remaining", va("%2.1f", timeRemaining ) );

		// [EN] Timer expired and not yet marked as game over: end the game once. / [RU] Таймер истёк и конец игры ещё не отмечен: завершить игру один раз.
		if ( timeRemaining <= 0.f && !gameOver ) {
			// [EN] Set game-over state (prevents further hits/scoring in UpdateBear). / [RU] Выставить состояние конца игры (блокирует дальнейшие попадания/счёт в UpdateBear).
			gameOver = true;
			// [EN] Request score handling; since gameOver is now true, UpdateScore will fire the GameOver event. / [RU] Запросить обработку счёта; так как gameOver теперь true, UpdateScore отправит событие GameOver.
			updateScore = true;
		}

		// [EN] Was a score update requested (a hit in UpdateBear or the timeout above)? / [RU] Было ли запрошено обновление счёта (попадание в UpdateBear или таймаут выше)?
		if ( updateScore ) {
			// [EN] Process score/level or emit GameOver (UpdateScore branches on gameOver). / [RU] Обработать счёт/уровень или отправить GameOver (UpdateScore ветвится по gameOver).
			UpdateScore();
			// [EN] Clear the request so UpdateScore runs only once (until another hit/timeout sets it). / [RU] Очистить запрос, чтобы UpdateScore сработал один раз (до следующего попадания/таймаута).
			updateScore = false;
		}
	}
}
