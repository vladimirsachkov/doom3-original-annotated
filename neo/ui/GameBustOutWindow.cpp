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
[EN] File overview (GameBustOutWindow.cpp): implementation of the arcade
     "Hell Bust-Out" mini-game shown inside Doom 3's GUI (Breakout/Arkanoid
     style). BOEntity is a simple textured sprite (ball, paddle, brick piece,
     power-up) that moves, fades and draws itself via idDeviceContext. BOBrick
     is a rectangle (brick or player paddle) with side collision checks, color
     forwarding and save reference to its BOEntity. idGameBustOutWindow owns
     the sprites, bricks/board rows, balls/power-ups, score/lives/level state;
     it builds brick grids from 9x12 RGBA TGA images, runs the per-frame
     UpdateGame loop (paddle following cursor, ball bouncing/breaking bricks,
     power-ups BIGPADDLE/MULTIBALL, score/extra ball/levels/Game Over), saves
     and restores its state, and exposes flags/events to .gui scripts. It is
     self-contained GUI entertainment and only affects the arcade screen and
     its sounds, not the main 3D game world (except scripts reacting to its
     events). Stock-code notes: right-side collisions return COLLIDE_LEFT,
     loaded power-ups are appended to balls in ReadFromSaveGame, and some
     removal loops skip an element after RemoveIndex.
[RU] Обзор файла (GameBustOutWindow.cpp): реализация аркадной мини-игры
     «Hell Bust-Out» в GUI Doom 3 (в стиле Breakout/Arkanoid). BOEntity —
     простой спрайт с текстурой (мяч, платформа, кирпич, бонус), который
     двигается, затухает и рисуется через idDeviceContext. BOBrick — прямоугольник
     (кирпич или платформа игрока) с проверкой столкновений по сторонам,
     передачей цвета и ссылкой на свой BOEntity. idGameBustOutWindow владеет
     спрайтами, кирпичами/рядами доски, мячами/бонусами, счётом/жизнями/уровнями;
     строит сетку кирпичей из RGBA-TGA 9x12, крутит покадровый UpdateGame
     (платформа за курсором, отскоки мяча/разрушение кирпичей, бонусы
     BIGPADDLE/MULTIBALL, счёт/доп. мяч/уровни/Game Over), сохраняет и
     восстанавливает состояние, отдаёт флаги/события скриптам .gui. Это
     самостоятельная забава в интерфейсе: влияет только на экран автомата и его
     звуки, а не на основной 3D-мир (кроме скриптов, реагирующих на события).
     Особенности оригинала: правая сторона в checkCollision возвращает
     COLLIDE_LEFT, загруженные бонусы в ReadFromSaveGame добавляются в balls,
     а циклы удаления после RemoveIndex могут пропускать элемент.
=============================================================================
*/
// [EN] Engine precompiled header (types, containers, math, declarations). / [RU] Предкомпилированный заголовок движка (типы, контейнеры, математика, объявления).
#include "../idlib/precompiled.h"
// [EN] MSVC precompiled-header stop marker. / [RU] Маркер остановки предкомпилированного заголовка MSVC.
#pragma hdrstop

// [EN] Session header: session->sw sound world used to play arcade sounds directly. / [RU] Заголовок сессии: session->sw (звуковой мир) для прямого проигрывания звуков автомата.
#include "../framework/Session_local.h"
// [EN] Renderer image loader API (R_LoadImage) used to load level board TGA files. / [RU] API загрузчика изображений рендерера (R_LoadImage) для загрузки TGA уровней.
#include "../renderer/Image.h"

// [EN] 2D device context used by BOEntity::Draw (DrawMaterialRotated). / [RU] 2D-контекст устройства для BOEntity::Draw (DrawMaterialRotated).
#include "DeviceContext.h"
// [EN] Base GUI window class idWindow (event handling, WinVars, state strings). / [RU] Базовый класс GUI-окна idWindow (события, WinVars, строки состояния).
#include "Window.h"
// [EN] Local user interface owner (gui->GetTime, cursor, named events, state strings). / [RU] Локальный интерфейс-владелец (gui->GetTime, курсор, именованные события, строки состояния).
#include "UserInterfaceLocal.h"
// [EN] Header declaring BOEntity, BOBrick and idGameBustOutWindow. / [RU] Заголовок с объявлениями BOEntity, BOBrick и idGameBustOutWindow.
#include "GameBustOutWindow.h"

// [EN] Ball radius in GUI units (12); used by collision checks and ball sprite size (diameter 24). / [RU] Радиус мяча в единицах GUI (12); используется в коллизиях и размере спрайта мяча (диаметр 24).
#define BALL_RADIUS		12.f
// [EN] Base ball speed in GUI units per second (250). / [RU] Базовая скорость мяча в единицах GUI в секунду (250).
#define BALL_SPEED		250.f
// [EN] Maximum ball speed cap (450) after ceiling speed-ups/level scaling. / [RU] Потолок скорости мяча (450) после ускорений/масштаба уровня.
#define BALL_MAXSPEED	450.f

// [EN] Dedicated sound channel 6 for unique arcade sounds (extra ball, power-up, game over, missed ball). / [RU] Выделенный звуковой канал 6 для уникальных звуков автомата (доп. мяч, бонус, game over, промах).
#define S_UNIQUE_CHANNEL	6

/*
*****************************************************************************
[EN] Section: BOEntity - movable/fading 2D sprite of the arcade mini-game.
[RU] Раздел: BOEntity - подвижный/затухающий 2D-спрайт аркадной мини-игры.
*****************************************************************************
*/
/*
*****************************************************************************
* BOEntity
****************************************************************************
*/
/*
================
[EN] BOEntity::BOEntity: constructor. Stores owning BustOut window, makes
     sprite visible, clears material name/pointer, sets default size 8x8,
     white color, POWERUP_NONE, zero position/velocity and removed=false,
     fadeOut=false. Actual material/size/color are assigned by the window when
     it creates ball/brick/paddle/power-up sprites. Visual state only.
[RU] BOEntity::BOEntity: конструктор. Сохраняет окно-владелец BustOut, делает
     спрайт видимым, очищает имя/указатель материала, ставит размер 8x8, белый
     цвет, POWERUP_NONE, нулевые позицию/скорость, removed=false, fadeOut=false.
     Реальные материал/размер/цвет назначает окно при создании мяча/кирпича/
     платформы/бонуса. Только визуальное состояние.
@param _game [EN] Owning BustOut mini-game window / [RU] Окно мини-игры-владелец
================
*/
BOEntity::BOEntity(idGameBustOutWindow* _game) {
	// [EN] Remember owning game window. / [RU] Запомнить окно-владельца игры.
	game = _game;
	// [EN] Sprite starts visible. / [RU] Спрайт изначально видим.
	visible = true;

	// [EN] Empty material name until SetMaterial. / [RU] Пустое имя материала до SetMaterial.
	materialName = "";
	// [EN] No material pointer yet. / [RU] Указателя материала ещё нет.
	material = NULL;
	// [EN] Default size 8x8 GUI units. / [RU] Размер по умолчанию 8x8 единиц GUI.
	width = height = 8;
	// [EN] Default opaque white color. / [RU] Цвет по умолчанию — непрозрачный белый.
	color = colorWhite;
	// [EN] No power-up type. / [RU] Тип бонуса отсутствует.
	powerup = POWERUP_NONE;

	// [EN] Zero initial position. / [RU] Начальная позиция в нуле.
	position.Zero();
	// [EN] Zero initial velocity. / [RU] Начальная скорость нулевая.
	velocity.Zero();

	// [EN] Not marked removed. / [RU] Не помечен на удаление.
	removed = false;
	// [EN] Fade-out disabled initially (bool assigned 0). / [RU] Затухание выключено (bool = 0).
	fadeOut = 0;
}

/*
================
[EN] BOEntity::~BOEntity: empty destructor. Sprite owns no heap resources;
     its material pointer is managed by the material system and its window is
     not owned. Actual removal from lists happens in UpdateGame/idGameBustOutWindow.
[RU] BOEntity::~BOEntity: пустой деструктор. Спрайт не владеет ресурсами кучи;
     материалом управляет система материалов, окно ему не принадлежит. Реальное
     удаление из списков делает UpdateGame/idGameBustOutWindow.
================
*/
BOEntity::~BOEntity() {
}

/*
======================
BOEntity::WriteToSaveGame
======================
*/
/*
================
[EN] BOEntity::WriteToSaveGame: writes sprite state to savegame: visible,
     materialName via window string helper (so material can be re-resolved),
     width, height, color, position, velocity, powerup type, removed and
     fadeOut flags. Preserves arcade sprites across save/load.
[RU] BOEntity::WriteToSaveGame: записывает состояние спрайта в сохранение:
     visible, materialName через строковый помощник окна (для повторного поиска
     материала), width, height, color, position, velocity, тип powerup, removed
     и fadeOut. Сохраняет спрайты автомата при сохранении/загрузке.
@param savefile [EN] Save file being written / [RU] Файл сохранения для записи
================
*/
void BOEntity::WriteToSaveGame( idFile *savefile ) {

	// [EN] Save visibility flag. / [RU] Сохранить флаг видимости.
	savefile->Write( &visible, sizeof(visible) );

	// [EN] Save material name string through window helper. / [RU] Сохранить строку materialName через помощник окна.
	game->WriteSaveGameString( materialName, savefile );

	// [EN] Save sprite width. / [RU] Сохранить ширину спрайта.
	savefile->Write( &width, sizeof(width) );
	// [EN] Save sprite height. / [RU] Сохранить высоту спрайта.
	savefile->Write( &height, sizeof(height) );

	// [EN] Save RGBA color. / [RU] Сохранить RGBA-цвет.
	savefile->Write( &color, sizeof(color) );
	// [EN] Save GUI position. / [RU] Сохранить позицию GUI.
	savefile->Write( &position, sizeof(position) );
	// [EN] Save velocity. / [RU] Сохранить скорость.
	savefile->Write( &velocity, sizeof(velocity) );

	// [EN] Save power-up type enum. / [RU] Сохранить enum типа бонуса.
	savefile->Write( &powerup, sizeof(powerup) );
	// [EN] Save removed flag. / [RU] Сохранить флаг removed.
	savefile->Write( &removed, sizeof(removed) );
	// [EN] Save fadeOut flag. / [RU] Сохранить флаг fadeOut.
	savefile->Write( &fadeOut, sizeof(fadeOut) );
}

/*
======================
BOEntity::ReadFromSaveGame
======================
*/
/*
================
[EN] BOEntity::ReadFromSaveGame: restores sprite from savegame. Rebinds
     owning game window, reads visibility, materialName string, re-resolves
     material with SetMaterial, then reads width/height/color/position/
     velocity/powerup/removed/fadeOut. Keeps arcade sprites identical after
     loading a saved game.
[RU] BOEntity::ReadFromSaveGame: восстанавливает спрайт из сохранения.
     Привязывает окно-владелец, читает visible, строку materialName, заново
     находит материал через SetMaterial, затем width/height/color/position/
     velocity/powerup/removed/fadeOut. Сохраняет спрайты автомата после загрузки.
@param savefile [EN] Save file being read / [RU] Файл сохранения для чтения
@param _game [EN] Owning BustOut window / [RU] Окно BustOut-владелец
================
*/
void BOEntity::ReadFromSaveGame( idFile *savefile, idGameBustOutWindow* _game ) {
	// [EN] Rebind owning game window. / [RU] Привязать окно-владелец.
	game = _game;

	// [EN] Restore visibility flag. / [RU] Восстановить видимость.
	savefile->Read( &visible, sizeof(visible) );

	// [EN] Read material name through window helper. / [RU] Прочитать materialName через помощник окна.
	game->ReadSaveGameString( materialName, savefile );
	// [EN] Resolve and assign material by restored name. / [RU] Найти и назначить материал по восстановленному имени.
	SetMaterial( materialName );

	// [EN] Restore sprite width. / [RU] Восстановить ширину.
	savefile->Read( &width, sizeof(width) );
	// [EN] Restore sprite height. / [RU] Восстановить высоту.
	savefile->Read( &height, sizeof(height) );

	// [EN] Restore color. / [RU] Восстановить цвет.
	savefile->Read( &color, sizeof(color) );
	// [EN] Restore position. / [RU] Восстановить позицию.
	savefile->Read( &position, sizeof(position) );
	// [EN] Restore velocity. / [RU] Восстановить скорость.
	savefile->Read( &velocity, sizeof(velocity) );

	// [EN] Restore power-up type. / [RU] Восстановить тип бонуса.
	savefile->Read( &powerup, sizeof(powerup) );
	// [EN] Restore removed flag. / [RU] Восстановить removed.
	savefile->Read( &removed, sizeof(removed) );
	// [EN] Restore fadeOut flag. / [RU] Восстановить fadeOut.
	savefile->Read( &fadeOut, sizeof(fadeOut) );
}

/*
======================
BOEntity::SetMaterial
======================
*/
/*
================
[EN] BOEntity::SetMaterial: stores material name string, resolves material
     through declManager->FindMaterial and sets its GUI sort order. Changes
     which texture the sprite draws (ball, brick, paddle, power-up, nodraw).
[RU] BOEntity::SetMaterial: сохраняет имя материала, находит материал через
     declManager->FindMaterial и задаёт GUI-порядок сортировки. Меняет текстуру
     спрайта (мяч, кирпич, платформа, бонус, nodraw).
@param name [EN] Material path/name / [RU] Имя/путь материала
================
*/
void BOEntity::SetMaterial(const char* name) {
	// [EN] Remember material name for saves. / [RU] Запомнить имя материала для сохранений.
	materialName = name;
	// [EN] Resolve material pointer from decl manager. / [RU] Найти указатель материала в менеджере деклараций.
	material = declManager->FindMaterial( name );
	// [EN] Draw in GUI sort group. / [RU] Рисовать в группе сортировки GUI.
	material->SetSort( SS_GUI );
}

/*
======================
BOEntity::SetSize
======================
*/
/*
================
[EN] BOEntity::SetSize: sets sprite width and height in GUI units. Used for
     ball (2*BALL_RADIUS), paddle, bricks and power-ups; controls both drawn
     rectangle and visual collision size in the mini-game.
[RU] BOEntity::SetSize: задаёт ширину и высоту спрайта в единицах GUI.
     Используется для мяча (2*BALL_RADIUS), платформы, кирпичей и бонусов;
     управляет и рисуемым прямоугольником, и визуальным размером в мини-игре.
@param _width [EN] Width in GUI units / [RU] Ширина в единицах GUI
@param _height [EN] Height in GUI units / [RU] Высота в единицах GUI
================
*/
void BOEntity::SetSize( float _width, float _height ) {
	// [EN] Set sprite width. / [RU] Задать ширину спрайта.
	width = _width;
	// [EN] Set sprite height. / [RU] Задать высоту спрайта.
	height = _height;
}

/*
======================
BOEntity::SetVisible
======================
*/
/*
================
[EN] BOEntity::SetColor: sets RGBA color/tint of the sprite. Note original
     banner comment above says SetVisible (copy/paste typo); this function
     actually assigns color channels used for drawing and alpha fading.
[RU] BOEntity::SetColor: задаёт RGBA-цвет/тон спрайта. Примечание: баннер выше
     ошибочно подписан SetVisible (опечатка оригинала); функция назначает
     цветовые каналы для отрисовки и альфа-затухания.
@param r [EN] Red 0..1 / [RU] Красный 0..1
@param g [EN] Green 0..1 / [RU] Зелёный 0..1
@param b [EN] Blue 0..1 / [RU] Синий 0..1
@param a [EN] Alpha 0..1 / [RU] Альфа 0..1
================
*/
void BOEntity::SetColor( float r, float g, float b, float a ) {
	// [EN] Set red channel. / [RU] Задать красный канал.
	color.x = r;
	// [EN] Set green channel. / [RU] Задать зелёный канал.
	color.y = g;
	// [EN] Set blue channel. / [RU] Задать синий канал.
	color.z = b;
	// [EN] Set alpha channel. / [RU] Задать альфа-канал.
	color.w = a;
}

/*
======================
BOEntity::SetVisible
======================
*/
/*
================
[EN] BOEntity::SetVisible: sets visibility flag. Invisible sprites are not
     drawn and are skipped by Update (e.g. new ball hidden until served).
[RU] BOEntity::SetVisible: задаёт флаг видимости. Невидимые спрайты не
     рисуются и пропускаются Update (например, новый мяч скрыт до подачи).
@param isVisible [EN] true to show, false to hide / [RU] true — показать, false — скрыть
================
*/
void BOEntity::SetVisible( bool isVisible ) {
	// [EN] Store visibility flag. / [RU] Сохранить флаг видимости.
	visible = isVisible;
}

/*
======================
BOEntity::Update
======================
*/
/*
================
[EN] BOEntity::Update: advances sprite by timeslice. Hidden sprites return
     immediately. Visible sprite moves position += velocity * timeslice; if
     fadeOut is true, alpha decreases by timeslice * 2.5 per second; when alpha
     reaches <= 0 it clamps to 0 and marks removed=true (window deletes it).
     Used for balls/power-ups motion and broken-brick fade-out in the mini-game.
[RU] BOEntity::Update: продвигает спрайт на timeslice. Скрытые спрайты сразу
     выходят. Видимый спрайт двигается position += velocity * timeslice; при
     fadeOut альфа уменьшается на timeslice * 2.5 в секунду; при альфе <= 0 она
     обнуляется и ставится removed=true (окно удалит его). Движение мячей/
     бонусов и затухание разбитых кирпичей в мини-игре.
@param timeslice [EN] Time step in seconds (0.016 in stock) / [RU] Шаг времени в секундах (0.016 в оригинале)
@param guiTime [EN] Current GUI time in ms (unused here) / [RU] Текущее время GUI в мс (не используется)
================
*/
void BOEntity::Update( float timeslice, int guiTime ) {

	// [EN] Hidden sprites neither move nor fade. / [RU] Скрытые спрайты не двигаются и не затухают.
	if ( !visible ) {
		// [EN] Skip update for hidden sprite. / [RU] Пропустить обновление скрытого спрайта.
		return;
	}

	// Move the entity
	// [EN] Existing comment "Move the entity" translated: integrate position from velocity over timeslice. / [RU] Перевод комментария «Move the entity»: интегрировать позицию по скорости за timeslice.
	position += velocity * timeslice;

	// Fade out the ent
	// [EN] Existing comment "Fade out the ent" translated: if fade-out active, decrease alpha. / [RU] Перевод комментария «Fade out the ent»: при активном затухании уменьшать альфу.
	if ( fadeOut ) {
		// [EN] Decrease alpha by 2.5 units per second * timeslice. / [RU] Уменьшить альфу на 2.5 единицы/с * timeslice.
		color.w -= timeslice * 2.5;

		// [EN] Alpha fully faded? / [RU] Альфа полностью исчезла?
		if ( color.w <= 0.f ) {
			// [EN] Clamp alpha to zero. / [RU] Ограничить альфу нулём.
			color.w = 0.f;
			// [EN] Mark sprite for removal by window. / [RU] Пометить спрайт на удаление окном.
			removed = true;
		}
	}
}

/*
======================
BOEntity::Draw
======================
*/
/*
================
[EN] BOEntity::Draw: if visible, draws a textured rectangle via device
     context at position (top-left), size width x height, with current
     material, RGBA color, texture scale 1,1 and 0-degree rotation. Produces
     the visible arcade sprites on screen.
[RU] BOEntity::Draw: если спрайт видим, рисует прямоугольник с текстурой через
     контекст устройства в позиции (левый верх), размером width x height,
     текущим материалом, RGBA-цветом, масштабом текстуры 1,1 и поворотом 0°.
     Создаёт видимые спрайты автомата на экране.
@param dc [EN] Device context for 2D drawing / [RU] Контекст устройства для 2D-отрисовки
================
*/
void BOEntity::Draw(idDeviceContext *dc) {
	// [EN] Only draw visible sprites. / [RU] Рисовать только видимые спрайты.
	if ( visible ) {
		// [EN] Draw material rectangle at position with size, color, scale 1x1 and zero rotation. / [RU] Нарисовать прямоугольник материала в позиции с размером, цветом, масштабом 1x1 и нулевым поворотом.
		dc->DrawMaterialRotated( position.x, position.y, width, height, material, color, 1.0f, 1.0f, DEG2RAD(0.f) );
	}
}

/*
*****************************************************************************
[EN] Section: BOBrick - rectangle (brick or paddle) in the BustOut mini-game.
[RU] Раздел: BOBrick - прямоугольник (кирпич или платформа) мини-игры BustOut.
*****************************************************************************
*/
/*
*****************************************************************************
* BOBrick
****************************************************************************
*/
/*
================
[EN] BOBrick::BOBrick: default constructor. Clears sprite pointer (NULL),
     zeroes x/y/width/height, sets powerup=POWERUP_NONE and isBroken=false.
     Used when bricks/paddle are created empty and filled later by
     ReadFromSaveGame.
[RU] BOBrick::BOBrick: конструктор по умолчанию. Обнуляет указатель спрайта
     (NULL), x/y/width/height, ставит powerup=POWERUP_NONE и isBroken=false.
     Используется при создании пустых кирпичей/платформы с заполнением позже в
     ReadFromSaveGame.
================
*/
BOBrick::BOBrick( void ) {
	// [EN] No linked sprite yet. / [RU] Связанного спрайта ещё нет.
	ent = NULL;
	// [EN] Zero geometry rectangle. / [RU] Нулевая геометрия прямоугольника.
	x = y = width = height = 0;
	// [EN] No bonus drops from this brick. / [RU] Бонус из кирпича не выпадает.
	powerup = POWERUP_NONE;
	// [EN] Brick is not broken. / [RU] Кирпич не разрушен.
	isBroken = false;
}

/*
================
[EN] BOBrick::BOBrick: full constructor. Stores rectangle position/size,
     binds BOEntity sprite _ent, sets powerup NONE and isBroken=false; moves
     sprite position to brick top-left, sets its size and "game/bustout/brick"
     material, then appends the sprite to the owning window's entities list.
     Used to create bricks and paddle; caller may override material/color/powerup.
[RU] BOBrick::BOBrick: полный конструктор. Сохраняет позицию/размер
     прямоугольника, привязывает спрайт _ent, ставит powerup NONE и
     isBroken=false; переносит позицию спрайта в левый верх кирпича, задаёт
     размер и материал "game/bustout/brick", затем добавляет спрайт в список
     entities окна. Используется для кирпичей и платформы; вызывающий может
     переопределить материал/цвет/бонус.
@param _ent [EN] Sprite drawing this brick / [RU] Спрайт, рисующий кирпич
@param _x [EN] Left X in GUI units / [RU] Левый X в единицах GUI
@param _y [EN] Top Y in GUI units / [RU] Верхний Y в единицах GUI
@param _width [EN] Width / [RU] Ширина
@param _height [EN] Height / [RU] Высота
================
*/
BOBrick::BOBrick( BOEntity *_ent, float _x, float _y, float _width, float _height ) {
	// [EN] Store linked sprite. / [RU] Сохранить связанный спрайт.
	ent = _ent;
	// [EN] Store left X. / [RU] Сохранить левый X.
	x = _x;
	// [EN] Store top Y. / [RU] Сохранить верхний Y.
	y = _y;
	// [EN] Store width. / [RU] Сохранить ширину.
	width = _width;
	// [EN] Store height. / [RU] Сохранить высоту.
	height = _height;
	// [EN] No power-up by default. / [RU] Бонуса по умолчанию нет.
	powerup = POWERUP_NONE;

	// [EN] Brick intact. / [RU] Кирпич цел.
	isBroken = false;

	// [EN] Align sprite X with brick left. / [RU] Совместить X спрайта с левым краем кирпича.
	ent->position.x = x;
	// [EN] Align sprite Y with brick top. / [RU] Совместить Y спрайта с верхним краем кирпича.
	ent->position.y = y;
	// [EN] Set sprite rectangle size. / [RU] Задать размер спрайта.
	ent->SetSize( width, height );
	// [EN] Use generic brick material initially. / [RU] Изначально использовать общий материал кирпича.
	ent->SetMaterial( "game/bustout/brick" );

	// [EN] Register sprite in owning window's entities list. / [RU] Зарегистрировать спрайт в списке entities окна-владельца.
	ent->game->entities.Append( ent );
}

/*
================
[EN] BOBrick::~BOBrick: empty destructor. Does not delete its BOEntity sprite
     because sprites are owned by idGameBustOutWindow::entities; board cleanup
     deletes BOBrick wrappers via DeleteContents while entity list deletes sprites.
[RU] BOBrick::~BOBrick: пустой деструктор. Не удаляет спрайт BOEntity, т.к.
     спрайтами владеет idGameBustOutWindow::entities; очистка доски удаляет
     обёртки BOBrick через DeleteContents, а список entities удаляет спрайты.
================
*/
BOBrick::~BOBrick( void ) {
}

/*
======================
BOBrick::WriteToSaveGame
======================
*/
/*
================
[EN] BOBrick::WriteToSaveGame: writes brick/paddle geometry (x,y,width,height),
     powerup type, isBroken flag and sprite index in ent->game->entities so
     ReadFromSaveGame can relink the same BOEntity. Preserves bricks/paddle
     across save/load in the arcade mini-game.
[RU] BOBrick::WriteToSaveGame: записывает геометрию (x,y,width,height), тип
     бонуса, флаг isBroken и индекс спрайта в ent->game->entities, чтобы
     ReadFromSaveGame привязал тот же BOEntity. Сохраняет кирпичи/платформу в
     сохранении мини-игры.
@param savefile [EN] Save file being written / [RU] Файл сохранения для записи
================
*/
void BOBrick::WriteToSaveGame( idFile *savefile ) {
	// [EN] Save left X. / [RU] Сохранить левый X.
	savefile->Write( &x, sizeof(x) );
	// [EN] Save top Y. / [RU] Сохранить верхний Y.
	savefile->Write( &y, sizeof(y) );
	// [EN] Save width. / [RU] Сохранить ширину.
	savefile->Write( &width, sizeof(width) );
	// [EN] Save height. / [RU] Сохранить высоту.
	savefile->Write( &height, sizeof(height) );

	// [EN] Save power-up type. / [RU] Сохранить тип бонуса.
	savefile->Write( &powerup, sizeof(powerup) );
	// [EN] Save broken flag. / [RU] Сохранить флаг разрушения.
	savefile->Write( &isBroken, sizeof(isBroken) );

	// [EN] Local int: index of linked sprite in window entities list. / [RU] Локальный int: индекс спрайта в списке entities окна.
	int index = ent->game->entities.FindIndex( ent );
	// [EN] Save sprite index for relinking. / [RU] Сохранить индекс спрайта для обратной привязки.
	savefile->Write( &index, sizeof(index) );
}

/*
======================
BOBrick::ReadFromSaveGame
======================
*/
/*
================
[EN] BOBrick::ReadFromSaveGame: reads geometry (x,y,width,height), powerup
     and isBroken, then reads saved sprite index and relinks ent =
     game->entities[index] (no bounds check in stock code). Restores brick or
     paddle state after loading a save.
[RU] BOBrick::ReadFromSaveGame: читает геометрию (x,y,width,height), powerup
     и isBroken, затем читает сохранённый индекс спрайта и привязывает ent =
     game->entities[index] (в оригинале без проверки границ). Восстанавливает
     состояние кирпича/платформы после загрузки сохранения.
@param savefile [EN] Save file being read / [RU] Файл сохранения для чтения
@param game [EN] Owning BustOut window / [RU] Окно BustOut-владелец
================
*/
void BOBrick::ReadFromSaveGame( idFile *savefile, idGameBustOutWindow *game ) {
	// [EN] Restore left X. / [RU] Восстановить левый X.
	savefile->Read( &x, sizeof(x) );
	// [EN] Restore top Y. / [RU] Восстановить верхний Y.
	savefile->Read( &y, sizeof(y) );
	// [EN] Restore width. / [RU] Восстановить ширину.
	savefile->Read( &width, sizeof(width) );
	// [EN] Restore height. / [RU] Восстановить высоту.
	savefile->Read( &height, sizeof(height) );

	// [EN] Restore power-up type. / [RU] Восстановить тип бонуса.
	savefile->Read( &powerup, sizeof(powerup) );
	// [EN] Restore broken flag. / [RU] Восстановить флаг разрушения.
	savefile->Read( &isBroken, sizeof(isBroken) );

	// [EN] Local int: saved sprite index. / [RU] Локальный int: сохранённый индекс спрайта.
	int index;
	// [EN] Read sprite index. / [RU] Прочитать индекс спрайта.
	savefile->Read( &index, sizeof(index) );
	// [EN] Relink sprite pointer from window entities list. / [RU] Привязать указатель спрайта из списка entities окна.
	ent = game->entities[index];
}

/*
======================
BOBrick::SetColor
======================
*/
/*
================
[EN] BOBrick::SetColor: forwards RGBA color to linked BOEntity so this brick
     or paddle is drawn with the color taken from level image (or default).
[RU] BOBrick::SetColor: передаёт RGBA-цвет связанному BOEntity, чтобы кирпич
     или платформа рисовались цветом из картинки уровня (или стандартным).
@param bcolor [EN] RGBA color (x=r, y=g, z=b, w=a) / [RU] RGBA-цвет (x=r, y=g, z=b, w=a)
================
*/
void BOBrick::SetColor( idVec4 bcolor ) {
	// [EN] Apply color channels to sprite. / [RU] Применить каналы цвета к спрайту.
	ent->SetColor( bcolor.x, bcolor.y, bcolor.z, bcolor.w );
}

/*
======================
BOBrick::checkCollision
======================
*/
/*
================
[EN] BOBrick::checkCollision: tests a ball represented by point pos (ball
     center) moving with velocity vel against the brick rectangle expanded by
     BALL_RADIUS. If brick is broken returns COLLIDE_NONE. Checks sides in
     order Bottom (requires vel.y < 0, ball below bottom), Top (vel.y > 0,
     ball above top), Left (vel.x > 0, ball left of left), Right (vel.x < 0,
     ball right of right); refuses sides ball is moving away from. For each
     side, if ball center projects inside edge segment, hit when perpendicular
     distance < BALL_RADIUS; otherwise checks circular corner distance with
     dominance condition on the nearest corner; returns first found side.
     Note original quirk: Right-side branch assigns COLLIDE_LEFT (not
     COLLIDE_RIGHT) in both hits, but UpdateBall handles LEFT/RIGHT together
     so horizontal bounce still happens. Used for paddle and brick bounces.
[RU] BOBrick::checkCollision: проверяет мяч точкой pos (центр) со скоростью vel
     относительно прямоугольника кирпича с запасом BALL_RADIUS. Если кирпич
     разрушен — COLLIDE_NONE. Стороны проверяются по порядку: низ (vel.y < 0,
     мяч ниже низа), верх (vel.y > 0, мяч выше верха), лево (vel.x > 0, мяч
     левее левого края), право (vel.x < 0, мяч правее правого); стороны, от
     которых мяч улетает, игнорируются. Для стороны: если центр проецируется
     внутрь отрезка стороны — удар при расстоянии по перпендикуляру <
     BALL_RADIUS; иначе проверяется круговая дистанция до ближайшего угла с
     условием доминирования; возвращается первая найденная сторона. Особенность
     оригинала: правая сторона присваивает COLLIDE_LEFT (не RIGHT) в обоих
     попаданиях, но UpdateBall обрабатывает LEFT/RIGHT вместе, поэтому отскок по
     X всё равно работает. Используется для платформы и кирпичей.
@param pos [EN] Ball center in GUI coordinates / [RU] Центр мяча в координатах GUI
@param vel [EN] Ball velocity vector / [RU] Вектор скорости мяча
@return [EN] Hit side or COLLIDE_NONE / [RU] Сторона удара или COLLIDE_NONE
================
*/
collideDir_t BOBrick::checkCollision( idVec2 pos, idVec2 vel ) {
	// [EN] Local points: edge endpoints / nearest corners. / [RU] Локальные точки: концы стороны / ближайшие углы.
	idVec2	ptA, ptB;
	// [EN] Local float: perpendicular distance to side. / [RU] Локальный float: расстояние по перпендикуляру к стороне.
	float	dist;

	// [EN] Default result: no collision. / [RU] Результат по умолчанию: нет столкновения.
	collideDir_t	result = COLLIDE_NONE;

	// [EN] Broken bricks do not collide anymore. / [RU] Разрушенные кирпичи больше не сталкиваются.
	if ( isBroken ) {
		// [EN] Return no collision. / [RU] Вернуть отсутствие столкновения.
		return result;
	}

	// Check for collision with each edge
	// [EN] Existing comment "Check for collision with each edge" translated: local vector from ball to corner used in corner tests. / [RU] Перевод комментария «Check for collision with each edge»: локальный вектор от мяча к углу для угловых проверок.
	idVec2 vec;

	// Bottom
	// [EN] Existing comment "Bottom" translated: bottom edge from (x, y+height) to (x+width, y+height). / [RU] Перевод комментария «Bottom»: нижняя сторона от (x, y+height) до (x+width, y+height).
	ptA.x = x;
	// [EN] Bottom edge left point Y. / [RU] Y левой точки нижней стороны.
	ptA.y = y + height;

	// [EN] Bottom edge right point X. / [RU] X правой точки нижней стороны.
	ptB.x = x + width;
	// [EN] Bottom edge right point Y. / [RU] Y правой точки нижней стороны.
	ptB.y = y + height;

	// [EN] Ball moving upward (vel.y < 0) and below bottom edge? / [RU] Мяч летит вверх (vel.y < 0) и ниже нижней стороны?
	if ( vel.y < 0 && pos.y > ptA.y ) {
		// [EN] Ball X projects inside edge segment? / [RU] X мяча проецируется внутрь отрезка?
		if( pos.x > ptA.x && pos.x < ptB.x ) {
			// [EN] Vertical distance from ball center to bottom edge. / [RU] Вертикальное расстояние от центра мяча до нижней стороны.
			dist = pos.y - ptA.y;

			// [EN] Within ball radius? / [RU] В пределах радиуса мяча?
			if ( dist < BALL_RADIUS ) {
				// [EN] Collision with bottom edge (bounce down). / [RU] Столкновение с нижней стороной (отскок вниз).
				result = COLLIDE_DOWN;
			}
		// [EN] Outside edge segment horizontally: corner circle test. / [RU] Вне отрезка по X: проверка круга у угла.
		} else {
			// [EN] Ball left of left corner? / [RU] Мяч левее левого угла?
			if ( pos.x <= ptA.x ) {
				// [EN] Vector to bottom-left corner. / [RU] Вектор к нижнему левому углу.
				vec = pos - ptA;
			// [EN] Ball right of right corner. / [RU] Мяч правее правого угла.
			} else {
				// [EN] Vector to bottom-right corner. / [RU] Вектор к нижнему правому углу.
				vec = pos - ptB;
			}

			// [EN] Corner hit: vertical separation dominates and corner distance < BALL_RADIUS. / [RU] Удар об угол: вертикальная составляющая доминирует и дистанция до угла < BALL_RADIUS.
			if ( (idMath::Fabs(vec.y) > idMath::Fabs(vec.x)) && (vec.LengthFast() < BALL_RADIUS) ) {
				// [EN] Treat bottom corner hit as bottom collision. / [RU] Удар об нижний угол считать столкновением с низом.
				result = COLLIDE_DOWN;
			}
		}
	}

	// [EN] No bottom collision: try top side. / [RU] Нижнего столкновения нет: проверить верх.
	if ( result == COLLIDE_NONE ) {
		// Top
		// [EN] Existing comment "Top" translated: top edge uses x/x+width already set above, Y = y. / [RU] Перевод комментария «Top»: верхняя сторона использует уже заданные x/x+width, Y = y.
		ptA.y = y;
		// [EN] Top edge right point Y. / [RU] Y правой точки верхней стороны.
		ptB.y = y;

		// [EN] Ball moving down (vel.y > 0) and above top edge? / [RU] Мяч летит вниз (vel.y > 0) и выше верхней стороны?
		if ( vel.y > 0 && pos.y < ptA.y ) {
			// [EN] Ball X inside top edge segment? / [RU] X мяча внутри верхнего отрезка?
			if( pos.x > ptA.x && pos.x < ptB.x ) {
				// [EN] Vertical distance from ball center to top edge. / [RU] Вертикальное расстояние до верхней стороны.
				dist = ptA.y - pos.y;

				// [EN] Within radius? / [RU] В пределах радиуса?
				if ( dist < BALL_RADIUS ) {
					// [EN] Collision with top edge (bounce up in code naming). / [RU] Столкновение с верхней стороной (COLLIDE_UP).
					result = COLLIDE_UP;
				}
			// [EN] Outside top segment: corner test. / [RU] Вне верхнего отрезка: проверка угла.
			} else {
				// [EN] Ball left of top-left corner? / [RU] Мяч левее верхнего левого угла?
				if ( pos.x <= ptA.x ) {
					// [EN] Vector to top-left corner. / [RU] Вектор к верхнему левому углу.
					vec = pos - ptA;
				// [EN] Otherwise ball right of top-right corner. / [RU] Иначе мяч правее верхнего правого угла.
				} else {
					// [EN] Vector to top-right corner. / [RU] Вектор к верхнему правому углу.
					vec = pos - ptB;
				}

				// [EN] Top corner hit condition. / [RU] Условие удара об верхний угол.
				if ( (idMath::Fabs(vec.y) > idMath::Fabs(vec.x)) && (vec.LengthFast() < BALL_RADIUS) ) {
					// [EN] Treat top corner hit as top collision. / [RU] Удар об верхний угол считать верхним столкновением.
					result = COLLIDE_UP;
				}
			}
		}

		// [EN] Still no hit: try left side. / [RU] Попадания нет: проверить левую сторону.
		if ( result == COLLIDE_NONE ) {
			// Left side
			// [EN] Existing comment "Left side" translated: left edge uses y/y+height already set above, X = x. / [RU] Перевод комментария «Left side»: левая сторона использует уже заданные y/y+height, X = x.
			ptA.x = x;
			// [EN] Left edge top point Y. / [RU] Y верхней точки левой стороны.
			ptA.y = y;

			// [EN] Left edge bottom point X. / [RU] X нижней точки левой стороны.
			ptB.x = x;
			// [EN] Left edge bottom point Y. / [RU] Y нижней точки левой стороны.
			ptB.y = y + height;

			// [EN] Ball moving right (vel.x > 0) and left of left edge? / [RU] Мяч летит вправо (vel.x > 0) и левее левой стороны?
			if ( vel.x > 0 && pos.x < ptA.x ) {
				// [EN] Ball Y inside left edge segment? / [RU] Y мяча внутри левого отрезка?
				if( pos.y > ptA.y && pos.y < ptB.y ) {
					// [EN] Horizontal distance to left edge. / [RU] Горизонтальное расстояние до левой стороны.
					dist = ptA.x - pos.x;

					// [EN] Within radius? / [RU] В пределах радиуса?
					if ( dist < BALL_RADIUS ) {
						// [EN] Collision with left side. / [RU] Столкновение с левой стороной.
						result = COLLIDE_LEFT;
					}
				// [EN] Outside left segment: corner test. / [RU] Вне левого отрезка: проверка угла.
				} else {
					// [EN] Ball above top-left corner? / [RU] Мяч выше верхнего левого угла?
					if ( pos.y <= ptA.y ) {
						// [EN] Vector to top-left corner. / [RU] Вектор к верхнему левому углу.
						vec = pos - ptA;
					// [EN] Otherwise below bottom-left corner. / [RU] Иначе ниже нижнего левого угла.
					} else {
						// [EN] Vector to bottom-left corner. / [RU] Вектор к нижнему левому углу.
						vec = pos - ptB;
					}

					// [EN] Corner hit: horizontal separation dominates and distance < radius. / [RU] Удар об угол: горизонтальная составляющая доминирует и дистанция < радиуса.
					if ( (idMath::Fabs(vec.x) >= idMath::Fabs(vec.y)) && (vec.LengthFast() < BALL_RADIUS) ) {
						// [EN] Treat left corner hit as left collision. / [RU] Удар об левый угол считать левым столкновением.
						result = COLLIDE_LEFT;
					}
				}
			}

			// [EN] Still no hit: try right side. / [RU] Попадания нет: проверить правую сторону.
			if ( result == COLLIDE_NONE ) {
				// Right side
				// [EN] Existing comment "Right side" translated: right edge uses y/y+height from left side, X = x+width. / [RU] Перевод комментария «Right side»: правая сторона использует y/y+height от левой, X = x+width.
				ptA.x = x + width;
				// [EN] Right edge bottom point X. / [RU] X нижней точки правой стороны.
				ptB.x = x + width;

				// [EN] Ball moving left (vel.x < 0) and right of right edge? / [RU] Мяч летит влево (vel.x < 0) и правее правой стороны?
				if ( vel.x < 0 && pos.x > ptA.x ) {
					// [EN] Ball Y inside right edge segment? / [RU] Y мяча внутри правого отрезка?
					if( pos.y > ptA.y && pos.y < ptB.y ) {
						// [EN] Horizontal distance to right edge. / [RU] Горизонтальное расстояние до правой стороны.
						dist = pos.x - ptA.x;

						// [EN] Within radius? / [RU] В пределах радиуса?
						if ( dist < BALL_RADIUS ) {
							// [EN] Original quirk: right-side edge hit assigns COLLIDE_LEFT (not COLLIDE_RIGHT); UpdateBall handles LEFT/RIGHT the same for X bounce. / [RU] Особенность оригинала: попадание в правую сторону ставит COLLIDE_LEFT (не COLLIDE_RIGHT); UpdateBall обрабатывает LEFT/RIGHT одинаково для отскока по X.
							result = COLLIDE_LEFT;
						}
					// [EN] Outside right segment: corner test. / [RU] Вне правого отрезка: проверка угла.
					} else {
						// [EN] Ball above top-right corner? / [RU] Мяч выше верхнего правого угла?
						if ( pos.y <= ptA.y ) {
							// [EN] Vector to top-right corner. / [RU] Вектор к верхнему правому углу.
							vec = pos - ptA;
						// [EN] Otherwise below bottom-right corner. / [RU] Иначе ниже нижнего правого угла.
						} else {
							// [EN] Vector to bottom-right corner. / [RU] Вектор к нижнему правому углу.
							vec = pos - ptB;
						}

						// [EN] Right corner distance/dominance condition. / [RU] Условие доминирования/дистанции для правого угла.
						if ( (idMath::Fabs(vec.x) >= idMath::Fabs(vec.y)) && (vec.LengthFast() < BALL_RADIUS) ) {
							// [EN] Original quirk: right-side corner hit also returns COLLIDE_LEFT instead of COLLIDE_RIGHT. / [RU] Особенность оригинала: удар об правый угол тоже возвращает COLLIDE_LEFT вместо COLLIDE_RIGHT.
							result = COLLIDE_LEFT;
						}
					}
				}

			}
		}
	}

	// [EN] Return first collision side found or COLLIDE_NONE. / [RU] Вернуть первую найденную сторону удара или COLLIDE_NONE.
	return result;
}

/*
*****************************************************************************
[EN] Section: idGameBustOutWindow - arcade "Hell Bust-Out" mini-game window.
[RU] Раздел: idGameBustOutWindow - окно аркадной мини-игры «Hell Bust-Out».
*****************************************************************************
*/
/*
*****************************************************************************
* idGameBustOutWindow
****************************************************************************
*/
/*
================
[EN] idGameBustOutWindow constructor with device context and GUI: passes
     both to idWindow base, stores dc and gui pointers and calls CommonInit()
     (precache materials/sounds, reset game state, create paddle, init board
     loading flags). Prepares the arcade mini-game for immediate drawing.
[RU] Конструктор idGameBustOutWindow с контекстом устройства и GUI: передаёт
     оба в базовый idWindow, сохраняет dc и gui и вызывает CommonInit()
     (предзагрузка материалов/звуков, сброс состояния, создание платформы,
     флаги загрузки доски). Готовит мини-игру к отрисовке.
@param d [EN] Device context for drawing / [RU] Контекст устройства для отрисовки
@param g [EN] Owning local user interface / [RU] Локальный интерфейс-владелец
================
*/
idGameBustOutWindow::idGameBustOutWindow(idDeviceContext *d, idUserInterfaceLocal *g) : idWindow(d, g) {
	// [EN] Store device context pointer. / [RU] Сохранить указатель контекста устройства.
	dc = d;
	// [EN] Store local GUI pointer. / [RU] Сохранить указатель локального GUI.
	gui = g;
	// [EN] Run common mini-game initialization. / [RU] Выполнить общую инициализацию мини-игры.
	CommonInit();
}

/*
================
[EN] idGameBustOutWindow constructor with GUI only: delegates to idWindow(g),
     stores gui and runs CommonInit(). Note this overload does not assign dc
     directly in the stock code (it may be provided elsewhere by idWindow/
     rendering setup); same initialization otherwise.
[RU] Конструктор idGameBustOutWindow только с GUI: вызывает idWindow(g),
     сохраняет gui и запускает CommonInit(). Примечание: в стоковом коде этот
     конструктор не присваивает dc напрямую (он может задаваться в idWindow/
     рендере отдельно); в остальном инициализация та же.
@param g [EN] Owning local user interface / [RU] Локальный интерфейс-владелец
================
*/
idGameBustOutWindow::idGameBustOutWindow(idUserInterfaceLocal *g) : idWindow(g) {
	// [EN] Store local GUI pointer. / [RU] Сохранить указатель локального GUI.
	gui = g;
	// [EN] Run common mini-game initialization. / [RU] Выполнить общую инициализацию мини-игры.
	CommonInit();
}

/*
================
[EN] idGameBustOutWindow::~idGameBustOutWindow: destroys all BOEntity
     sprites in entities (DeleteContents(true)), then frees heap buffer
     levelBoardData with Mem_Free. Stock note: BOBrick wrappers in board rows
     and paddle are not explicitly deleted here (their sprites are deleted via
     entities), so this is an original cleanup quirk/leak risk.
[RU] idGameBustOutWindow::~idGameBustOutWindow: удаляет все спрайты BOEntity
     из entities (DeleteContents(true)), затем освобождает буфер levelBoardData
     через Mem_Free. Особенность оригинала: обёртки BOBrick в board и paddle
     здесь явно не удаляются (их спрайты удаляются через entities), возможна
     утечка обёрток BOBrick.
================
*/
idGameBustOutWindow::~idGameBustOutWindow() {
	// [EN] Delete all owned BOEntity sprite objects and clear list. / [RU] Удалить все принадлежащие спрайты BOEntity и очистить список.
	entities.DeleteContents(true);

	// [EN] Free cached level image buffer. / [RU] Освободить буфер картинок уровней.
	Mem_Free( levelBoardData );
}

/*
=============================
idGameBustOutWindow::WriteToSaveGame
=============================
*/
/*
================
[EN] idGameBustOutWindow::WriteToSaveGame: saves base idWindow data, the five
     GUI script flags (gamerunning/onFire/onContinue/onNewGame/onNewLevel),
     timeSlice, gameOver, numLevels, numBricks, currentLevel, updateScore,
     gameScore, nextBallScore, bigPaddleTime, paddleVelocity, ballSpeed,
     ballsRemaining, ballsInPlay, ballHitCeiling; level image data is not saved
     (reloaded with GUI). Then saves every BOEntity in entities, indices of
     active balls and powerUps in entities, the paddle BOBrick and every brick
     in each board row. Preserves arcade state across savegames.
[RU] idGameBustOutWindow::WriteToSaveGame: сохраняет базовые данные idWindow,
     пять скриптовых флагов GUI (gamerunning/onFire/onContinue/onNewGame/
     onNewLevel), timeSlice, gameOver, numLevels, numBricks, currentLevel,
     updateScore, gameScore, nextBallScore, bigPaddleTime, paddleVelocity,
     ballSpeed, ballsRemaining, ballsInPlay, ballHitCeiling; картинки уровней
     не сохраняются (перезагружаются с GUI). Затем сохраняет все BOEntity из
     entities, индексы активных мячей и бонусов в entities, платформу BOBrick и
     все кирпичи каждого ряда board. Сохраняет состояние автомата в сейвах.
@param savefile [EN] Save file being written / [RU] Файл сохранения для записи
================
*/
void idGameBustOutWindow::WriteToSaveGame( idFile *savefile ) {
	// [EN] Save base window state first. / [RU] Сначала сохранить базовое состояние окна.
	idWindow::WriteToSaveGame( savefile );

	// [EN] Save gamerunning flag. / [RU] Сохранить флаг gamerunning.
	gamerunning.WriteToSaveGame( savefile );
	// [EN] Save onFire flag. / [RU] Сохранить флаг onFire.
	onFire.WriteToSaveGame( savefile );
	// [EN] Save onContinue flag. / [RU] Сохранить флаг onContinue.
	onContinue.WriteToSaveGame( savefile );
	// [EN] Save onNewGame flag. / [RU] Сохранить флаг onNewGame.
	onNewGame.WriteToSaveGame( savefile );
	// [EN] Save onNewLevel flag. / [RU] Сохранить флаг onNewLevel.
	onNewLevel.WriteToSaveGame( savefile );

	// [EN] Save fixed simulation time step. / [RU] Сохранить шаг симуляции timeSlice.
	savefile->Write( &timeSlice, sizeof(timeSlice) );
	// [EN] Save gameOver flag. / [RU] Сохранить флаг gameOver.
	savefile->Write( &gameOver, sizeof(gameOver) );
	// [EN] Save number of level images. / [RU] Сохранить число уровней numLevels.
	savefile->Write( &numLevels, sizeof(numLevels) );

	// Board Data is loaded when GUI is loaded, don't need to save

	// [EN] Existing comment above translated: board images are loaded with GUI and not saved; save remaining brick count. / [RU] Перевод комментария выше: картинки доски загружаются с GUI и не сохраняются; сохранить число оставшихся кирпичей.
	savefile->Write( &numBricks, sizeof(numBricks) );
	// [EN] Save current level number. / [RU] Сохранить номер текущего уровня.
	savefile->Write( &currentLevel, sizeof(currentLevel) );

	// [EN] Save pending score update flag. / [RU] Сохранить флаг updateScore.
	savefile->Write( &updateScore, sizeof(updateScore) );
	// [EN] Save current game score. / [RU] Сохранить текущий счёт gameScore.
	savefile->Write( &gameScore, sizeof(gameScore) );
	// [EN] Save next extra-ball score threshold. / [RU] Сохранить порог следующего доп. мяча.
	savefile->Write( &nextBallScore, sizeof(nextBallScore) );

	// [EN] Save big-paddle power-up expiry GUI time. / [RU] Сохранить время окончания bigPaddleTime.
	savefile->Write( &bigPaddleTime, sizeof(bigPaddleTime) );
	// [EN] Save paddle horizontal velocity. / [RU] Сохранить скорость платформы paddleVelocity.
	savefile->Write( &paddleVelocity, sizeof(paddleVelocity) );

	// [EN] Save current ball speed. / [RU] Сохранить скорость мяча ballSpeed.
	savefile->Write( &ballSpeed, sizeof(ballSpeed) );
	// [EN] Save spare balls/lives count. / [RU] Сохранить число запасных мячей ballsRemaining.
	savefile->Write( &ballsRemaining, sizeof(ballsRemaining) );
	// [EN] Save active balls count. / [RU] Сохранить число активных мячей ballsInPlay.
	savefile->Write( &ballsInPlay, sizeof(ballsInPlay) );
	// [EN] Save ceiling-hit flag. / [RU] Сохранить флаг ballHitCeiling.
	savefile->Write( &ballHitCeiling, sizeof(ballHitCeiling) );

	// Write Entities
	// [EN] Existing comment "Write Entities" translated: local int i for loops; count sprites before writing. / [RU] Перевод комментария «Write Entities»: локальный int i для циклов; посчитать число спрайтов перед записью.
	int i;
	// [EN] Local int: number of sprites/items written in section. / [RU] Локальный int: число спрайтов/элементов в секции.
	int numberOfEnts = entities.Num();
	// [EN] Write entity count. / [RU] Записать число сущностей.
	savefile->Write( &numberOfEnts, sizeof(numberOfEnts) );
	// [EN] Loop over sprites to save each BOEntity. / [RU] Цикл по спрайтам для сохранения каждого BOEntity.
	for ( i=0; i<numberOfEnts; i++ ) {
		// [EN] Save sprite i state. / [RU] Сохранить состояние спрайта i.
		entities[i]->WriteToSaveGame( savefile );
	}

	// Write Balls
	// [EN] Existing comment "Write Balls" translated: count active ball sprites; save their indices in entities. / [RU] Перевод комментария «Write Balls»: посчитать активные мячи; сохранить их индексы в entities.
	numberOfEnts = balls.Num();
	// [EN] Write ball count. / [RU] Записать число мячей.
	savefile->Write( &numberOfEnts, sizeof(numberOfEnts) );
	// [EN] Loop over active balls. / [RU] Цикл по активным мячам.
	for ( i=0; i<numberOfEnts; i++ ) {
		// [EN] Local int: index of ball sprite in entities list. / [RU] Локальный int: индекс спрайта мяча в entities.
		int ballIndex = entities.FindIndex( balls[i] );
		// [EN] Write ball index reference. / [RU] Записать индекс мяча.
		savefile->Write( &ballIndex, sizeof(ballIndex) );
	}

	// Write Powerups
	// [EN] Existing comment "Write Powerups" translated: save count and entity indices of active falling power-up sprites. / [RU] Перевод комментария «Write Powerups»: сохранить число и индексы активных падающих бонусов.
	numberOfEnts = powerUps.Num();
	// [EN] Write power-up count. / [RU] Записать число бонусов.
	savefile->Write( &numberOfEnts, sizeof(numberOfEnts) );
	// [EN] Loop over active power-ups. / [RU] Цикл по активным бонусам.
	for ( i=0; i<numberOfEnts; i++ ) {
		// [EN] Local int: index of power-up sprite in entities list. / [RU] Локальный int: индекс спрайта бонуса в entities.
		int powerIndex = entities.FindIndex( powerUps[i] );
		// [EN] Write power-up index reference. / [RU] Записать индекс бонуса.
		savefile->Write( &powerIndex, sizeof(powerIndex) );
	}

	// Write paddle
	// [EN] Existing comment "Write paddle" translated: save paddle brick geometry/state and sprite index. / [RU] Перевод комментария «Write paddle»: сохранить геометрию/состояние платформы и индекс спрайта.
	paddle->WriteToSaveGame( savefile );

	// Write Bricks
	// [EN] Existing comment "Write Bricks" translated: local row loop index for board rows. / [RU] Перевод комментария «Write Bricks»: локальный индекс row для рядов доски.
	int row;
	// [EN] Loop over all 12 board rows. / [RU] Цикл по всем 12 рядам доски.
	for ( row=0; row<BOARD_ROWS; row++ ) {
		// [EN] Number of bricks remaining in row. / [RU] Число кирпичей в ряду.
		numberOfEnts = board[row].Num();
		// [EN] Write row brick count. / [RU] Записать число кирпичей ряда.
		savefile->Write( &numberOfEnts, sizeof(numberOfEnts) );
		// [EN] Loop over row bricks. / [RU] Цикл по кирпичам ряда.
		for ( i=0; i<numberOfEnts; i++ ) {
			// [EN] Save brick state. / [RU] Сохранить состояние кирпича.
			board[row][i]->WriteToSaveGame( savefile );
		}
	}
}

/*
=============================
idGameBustOutWindow::ReadFromSaveGame
=============================
*/
/*
================
[EN] idGameBustOutWindow::ReadFromSaveGame: restores base window, deletes
     old paddle and clears entities list (stock note: board rows are not
     cleared here, assuming fresh GUI state), reads script flags, timers,
     gameOver, level counters/score/lives/ball flags/ballSpeed/paddle data.
     Recreates BOEntity sprites from entities section; restores ball list from
     saved entity indices; reads power-up indices but original code appends
     them to `balls` instead of `powerUps` (stock bug: restored power-ups become
     balls and powerUps stays empty). Restores paddle BOBrick and board rows
     (new BOBrick per saved brick, relinked to entities). Resumes saved game.
[RU] idGameBustOutWindow::ReadFromSaveGame: восстанавливает базовое окно, удаляет
     старую платформу и очищает список entities (особенность: board здесь не
     очищается, предполагается свежее состояние GUI), читает скриптовые флаги,
     таймеры, gameOver, счётчики уровней/счёт/жизни/флаги мяча/скорость/данные
     платформы. Заново создаёт спрайты BOEntity из секции entities;
     восстанавливает список мячей по сохранённым индексам; читает индексы
     бонусов, но оригинал добавляет их в `balls`, а не в `powerUps` (баг
     оригинала: бонусы становятся мячами, powerUps пуст). Восстанавливает
     платформу BOBrick и ряды доски (новый BOBrick на кирпич с привязкой к
     entities). Продолжает сохранённую игру.
@param savefile [EN] Save file being read / [RU] Файл сохранения для чтения
================
*/
void idGameBustOutWindow::ReadFromSaveGame( idFile *savefile ) {
	// [EN] Read base window state. / [RU] Прочитать базовое состояние окна.
	idWindow::ReadFromSaveGame( savefile );

	// Clear out existing paddle and entities from GUI load
	// [EN] Existing comment above translated: remove paddle created during GUI load and all loaded sprites before restoring from save. / [RU] Перевод комментария выше: удалить платформу, созданную при загрузке GUI, и все загруженные спрайты перед восстановлением из сохранения.
	delete paddle;
	// [EN] Delete all old BOEntity sprites. / [RU] Удалить все старые спрайты BOEntity.
	entities.DeleteContents( true );

	// [EN] Restore gamerunning flag. / [RU] Восстановить флаг gamerunning.
	gamerunning.ReadFromSaveGame( savefile );
	// [EN] Restore onFire flag. / [RU] Восстановить onFire.
	onFire.ReadFromSaveGame( savefile );
	// [EN] Restore onContinue flag. / [RU] Восстановить onContinue.
	onContinue.ReadFromSaveGame( savefile );
	// [EN] Restore onNewGame flag. / [RU] Восстановить onNewGame.
	onNewGame.ReadFromSaveGame( savefile );
	// [EN] Restore onNewLevel flag. / [RU] Восстановить onNewLevel.
	onNewLevel.ReadFromSaveGame( savefile );

	// [EN] Restore timeSlice. / [RU] Восстановить timeSlice.
	savefile->Read( &timeSlice, sizeof(timeSlice) );
	// [EN] Restore gameOver. / [RU] Восстановить gameOver.
	savefile->Read( &gameOver, sizeof(gameOver) );
	// [EN] Restore numLevels. / [RU] Восстановить numLevels.
	savefile->Read( &numLevels, sizeof(numLevels) );

	// Board Data is loaded when GUI is loaded, don't need to save

	// [EN] Existing comment above translated: level board images are loaded with GUI, not saved; restore remaining brick count. / [RU] Перевод комментария выше: картинки доски загружаются с GUI, не сохраняются; восстановить число оставшихся кирпичей.
	savefile->Read( &numBricks, sizeof(numBricks) );
	// [EN] Restore currentLevel. / [RU] Восстановить currentLevel.
	savefile->Read( &currentLevel, sizeof(currentLevel) );

	// [EN] Restore updateScore flag. / [RU] Восстановить updateScore.
	savefile->Read( &updateScore, sizeof(updateScore) );
	// [EN] Restore gameScore. / [RU] Восстановить gameScore.
	savefile->Read( &gameScore, sizeof(gameScore) );
	// [EN] Restore nextBallScore. / [RU] Восстановить nextBallScore.
	savefile->Read( &nextBallScore, sizeof(nextBallScore) );

	// [EN] Restore bigPaddleTime. / [RU] Восстановить bigPaddleTime.
	savefile->Read( &bigPaddleTime, sizeof(bigPaddleTime) );
	// [EN] Restore paddleVelocity. / [RU] Восстановить paddleVelocity.
	savefile->Read( &paddleVelocity, sizeof(paddleVelocity) );

	// [EN] Restore ballSpeed. / [RU] Восстановить ballSpeed.
	savefile->Read( &ballSpeed, sizeof(ballSpeed) );
	// [EN] Restore ballsRemaining. / [RU] Восстановить ballsRemaining.
	savefile->Read( &ballsRemaining, sizeof(ballsRemaining) );
	// [EN] Restore ballsInPlay. / [RU] Восстановить ballsInPlay.
	savefile->Read( &ballsInPlay, sizeof(ballsInPlay) );
	// [EN] Restore ballHitCeiling. / [RU] Восстановить ballHitCeiling.
	savefile->Read( &ballHitCeiling, sizeof(ballHitCeiling) );

	// [EN] Local int loop index. / [RU] Локальный int-индекс цикла.
	int i;
	// [EN] Local int section count read from save. / [RU] Локальный int: число элементов секции из сохранения.
	int numberOfEnts;

	// Read entities
	// [EN] Existing comment "Read entities" translated: read sprite count from save. / [RU] Перевод комментария «Read entities»: прочитать число спрайтов из сохранения.
	savefile->Read( &numberOfEnts, sizeof(numberOfEnts) );
	// [EN] Loop over saved sprites. / [RU] Цикл по сохранённым спрайтам.
	for ( i=0; i<numberOfEnts; i++ ) {
		// [EN] Local pointer: recreated sprite. / [RU] Локальный указатель: воссозданный спрайт.
		BOEntity *ent;

		// [EN] Allocate new sprite bound to this window. / [RU] Выделить новый спрайт с привязкой к окну.
		ent = new BOEntity( this );
		// [EN] Restore sprite fields from save. / [RU] Восстановить поля спрайта из сохранения.
		ent->ReadFromSaveGame( savefile, this );
		// [EN] Append sprite to entities list. / [RU] Добавить спрайт в список entities.
		entities.Append( ent );
	}

	// Read balls
	// [EN] Existing comment "Read balls" translated: read active ball count. / [RU] Перевод комментария «Read balls»: прочитать число активных мячей.
	savefile->Read( &numberOfEnts, sizeof(numberOfEnts) );
	// [EN] Loop over saved balls. / [RU] Цикл по сохранённым мячам.
	for ( i=0; i<numberOfEnts; i++ ) {
		// [EN] Local int: sprite index of ball. / [RU] Локальный int: индекс спрайта мяча.
		int ballIndex;
		// [EN] Read ball sprite index. / [RU] Прочитать индекс спрайта мяча.
		savefile->Read( &ballIndex, sizeof(ballIndex) );
		// [EN] Resolve ball entity pointer and append to balls list. / [RU] Найти указатель мяча и добавить в список balls.
		balls.Append( entities[ballIndex] );
	}

	// Read powerups
	// [EN] Existing comment "Read powerups" translated: read active power-up count. / [RU] Перевод комментария «Read powerups»: прочитать число активных бонусов.
	savefile->Read( &numberOfEnts, sizeof(numberOfEnts) );
	// [EN] Loop over saved power-ups. / [RU] Цикл по сохранённым бонусам.
	for ( i=0; i<numberOfEnts; i++ ) {
		// [EN] Local int: sprite index of power-up. / [RU] Локальный int: индекс спрайта бонуса.
		int powerIndex;
		// [EN] Read power-up sprite index. / [RU] Прочитать индекс спрайта бонуса.
		savefile->Read( &powerIndex, sizeof(powerIndex) );
		// [EN] Original bug: resolved power-up sprite is appended to `balls` instead of `powerUps` (so loaded bonuses act as balls; powerUps stays empty). / [RU] Баг оригинала: найденный спрайт бонуса добавляется в `balls`, а не в `powerUps` (загруженные бонусы ведут себя как мячи; powerUps пуст).
		balls.Append( entities[powerIndex] );
	}

	// Read paddle
	// [EN] Existing comment "Read paddle" translated: allocate new paddle brick object. / [RU] Перевод комментария «Read paddle»: выделить новый объект платформы BOBrick.
	paddle = new BOBrick();
	// [EN] Restore paddle geometry and sprite link from save. / [RU] Восстановить геометрию платформы и ссылку на спрайт из сохранения.
	paddle->ReadFromSaveGame( savefile, this );

	// Read board
	// [EN] Existing comment "Read board" translated: local row index for board rows. / [RU] Перевод комментария «Read board»: локальный индекс row для рядов доски.
	int row;
	// [EN] Loop over saved board rows. / [RU] Цикл по сохранённым рядам доски.
	for ( row=0; row<BOARD_ROWS; row++ ) {
		// [EN] Read brick count in row. / [RU] Прочитать число кирпичей в ряду.
		savefile->Read( &numberOfEnts, sizeof(numberOfEnts) );
		// [EN] Loop over saved bricks in row. / [RU] Цикл по сохранённым кирпичам ряда.
		for ( i=0; i<numberOfEnts; i++ ) {
			// [EN] Allocate new brick wrapper. / [RU] Выделить новую обёртку кирпича.
			BOBrick *brick = new BOBrick();
			// [EN] Restore brick state and relink its sprite. / [RU] Восстановить состояние кирпича и привязать его спрайт.
			brick->ReadFromSaveGame( savefile, this );
			// [EN] Append restored brick to row. / [RU] Добавить восстановленный кирпич в ряд.
			board[row].Append( brick );
		}
	}
}

/*
=============================
idGameBustOutWindow::ResetGameState
=============================
*/
/*
================
[EN] idGameBustOutWindow::ResetGameState: resets mini-game to a fresh game:
     clears script flags gamerunning/gameOver/onFire/onContinue/onNewGame/
     onNewLevel, sets timeSlice=0.016 (16 ms simulation step), ballsRemaining=3,
     ballSpeed=BALL_SPEED, ballsInPlay=0, updateScore=false, numBricks=0,
     currentLevel=1, gameScore=0, bigPaddleTime=0, nextBallScore=gameScore+
     10000, then clears the board (removing bricks/power-ups and resetting
     ballHitCeiling). Used by CommonInit and New Game; resets play state only.
[RU] idGameBustOutWindow::ResetGameState: сбрасывает мини-игру в новую партию:
     обнуляет флаги gamerunning/gameOver/onFire/onContinue/onNewGame/
     onNewLevel, ставит timeSlice=0.016 (шаг 16 мс), ballsRemaining=3,
     ballSpeed=BALL_SPEED, ballsInPlay=0, updateScore=false, numBricks=0,
     currentLevel=1, gameScore=0, bigPaddleTime=0, nextBallScore=gameScore+
     10000, затем очищает доску (удаляет кирпичи/бонусы и сбрасывает
     ballHitCeiling). Используется в CommonInit и New Game; сбрасывает только
     состояние партии.
================
*/
void idGameBustOutWindow::ResetGameState() {
	// [EN] Mini-game loop not running. / [RU] Игровой цикл мини-игры не идёт.
	gamerunning = false;
	// [EN] Not in game-over state. / [RU] Не состояние game over.
	gameOver = false;
	// [EN] Clear onFire input flag. / [RU] Сбросить флаг onFire.
	onFire = false;
	// [EN] Clear onContinue flag. / [RU] Сбросить флаг onContinue.
	onContinue = false;
	// [EN] Clear onNewGame flag. / [RU] Сбросить флаг onNewGame.
	onNewGame = false;
	// [EN] Clear onNewLevel flag. / [RU] Сбросить флаг onNewLevel.
	onNewLevel = false;

	// Game moves forward 16 milliseconds every frame
	// [EN] Existing comment above translated: fixed 16 ms game step (0.016 s) per frame. / [RU] Перевод комментария выше: фиксированный шаг 16 мс (0.016 с) за кадр.
	timeSlice = 0.016f;
	// [EN] Three spare balls/lives at start. / [RU] Три запасных мяча/жизни на старте.
	ballsRemaining = 3;
	// [EN] Base ball speed from macro. / [RU] Базовая скорость мяча из макроса.
	ballSpeed = BALL_SPEED;
	// [EN] No ball in play initially. / [RU] В игре нет мячей изначально.
	ballsInPlay = 0;
	// [EN] No pending score update. / [RU] Нет отложенного обновления счёта.
	updateScore = false;
	// [EN] Zero bricks remaining. / [RU] Оставшихся кирпичей ноль.
	numBricks = 0;
	// [EN] Start at level 1. / [RU] Начать с уровня 1.
	currentLevel = 1;
	// [EN] Score starts at zero. / [RU] Счёт начинается с нуля.
	gameScore = 0;
	// [EN] Big-paddle effect not active. / [RU] Бонус большой платформы не активен.
	bigPaddleTime = 0;
	// [EN] Next extra ball at 10000 points. / [RU] Следующий доп. мяч на 10000 очков.
	nextBallScore = gameScore + 10000;

	// [EN] Remove old bricks/power-ups and clear ceiling flag. / [RU] Убрать старые кирпичи/бонусы и сбросить флаг потолка.
	ClearBoard();
}

/*
=============================
idGameBustOutWindow::CommonInit
=============================
*/
/*
================
[EN] idGameBustOutWindow::CommonInit: precaches all arcade materials
     (game/bustout/ball, doublepaddle, powerup_bigpaddle, powerup_multiball,
     brick) and sounds (arcade_ballbounce, arcade_brickhit, arcade_missedball,
     arcade_sadsound, arcade_extraball, arcade_powerup), resets game state,
     initializes level data flags (numLevels=0, boardDataLoaded=false,
     levelBoardData=NULL) and creates the player paddle BOEntity at
     (260,440) size 96x24 via BOBrick with "game/bustout/paddle" material.
     Called by both constructors; prepares sprites/state for the mini-game.
[RU] idGameBustOutWindow::CommonInit: предзагружает все материалы автомата
     (game/bustout/ball, doublepaddle, powerup_bigpaddle, powerup_multiball,
     brick) и звуки (arcade_ballbounce, arcade_brickhit, arcade_missedball,
     arcade_sadsound, arcade_extraball, arcade_powerup), сбрасывает состояние
     игры, инициализирует флаги данных уровней (numLevels=0,
     boardDataLoaded=false, levelBoardData=NULL) и создаёт платформу игрока
     BOEntity в (260,440) размером 96x24 через BOBrick с материалом
     "game/bustout/paddle". Вызывается обоими конструкторами.
================
*/
void idGameBustOutWindow::CommonInit() {
	// [EN] Local pointer: temporary sprite for paddle creation. / [RU] Локальный указатель: временный спрайт для создания платформы.
	BOEntity *ent;

	// Precache images
	// [EN] Existing comment "Precache images" translated: precache ball material. / [RU] Перевод комментария «Precache images»: предзагрузить материал мяча.
	declManager->FindMaterial( "game/bustout/ball" );
	// [EN] Precache double (big) paddle material. / [RU] Предзагрузить материал большой платформы.
	declManager->FindMaterial( "game/bustout/doublepaddle" );
	// [EN] Precache big-paddle power-up icon material. / [RU] Предзагрузить материал бонуса bigpaddle.
	declManager->FindMaterial( "game/bustout/powerup_bigpaddle" );
	// [EN] Precache multiball power-up icon material. / [RU] Предзагрузить материал бонуса multiball.
	declManager->FindMaterial( "game/bustout/powerup_multiball" );
	// [EN] Precache brick material. / [RU] Предзагрузить материал кирпича.
	declManager->FindMaterial( "game/bustout/brick" );

	// Precache sounds
	// [EN] Existing comment "Precache sounds" translated: precache ball bounce sound. / [RU] Перевод комментария «Precache sounds»: предзагрузить звук отскока мяча.
	declManager->FindSound( "arcade_ballbounce" );
	// [EN] Precache brick hit sound. / [RU] Предзагрузить звук удара по кирпичу.
	declManager->FindSound( "arcade_brickhit" );
	// [EN] Precache missed-ball sound. / [RU] Предзагрузить звук потерянного мяча.
	declManager->FindSound( "arcade_missedball" );
	// [EN] Precache game-over sad sound. / [RU] Предзагрузить грустный звук game over.
	declManager->FindSound( "arcade_sadsound" );
	// [EN] Precache extra-ball sound. / [RU] Предзагрузить звук доп. мяча.
	declManager->FindSound( "arcade_extraball" );
	// [EN] Precache power-up sound. / [RU] Предзагрузить звук бонуса.
	declManager->FindSound( "arcade_powerup" );

	// [EN] Reset all game flags/counters and clear board. / [RU] Сбросить флаги/счётчики игры и очистить доску.
	ResetGameState();

	// [EN] Level count unknown until .gui numLevels is parsed. / [RU] Число уровней неизвестно до разбора numLevels в .gui.
	numLevels = 0;
	// [EN] Level image cache not loaded yet. / [RU] Кэш картинок уровней ещё не загружен.
	boardDataLoaded = false;
	// [EN] No level board buffer allocated. / [RU] Буфер картинок уровней не выделен.
	levelBoardData = NULL;

	// Create Paddle
	// [EN] Existing comment "Create Paddle" translated: allocate paddle sprite bound to window. / [RU] Перевод комментария «Create Paddle»: выделить спрайт платформы окна.
	ent = new BOEntity( this );
	// [EN] Create paddle brick at (260,440), size 96x24, linking sprite and registering it in entities. / [RU] Создать платформу-кирпич в (260,440) размером 96x24 с регистрацией спрайта в entities.
	paddle = new BOBrick( ent, 260.f, 440.f, 96.f, 24.f );
	// [EN] Override paddle sprite material with dedicated paddle texture. / [RU] Переопределить материал спрайта платформы на специальный paddle.
	paddle->ent->SetMaterial( "game/bustout/paddle" );
}

/*
=============================
idGameBustOutWindow::HandleEvent
=============================
*/
/*
================
[EN] idGameBustOutWindow::HandleEvent: GUI input handler for the arcade
     window. Reads key=event->evValue, calls idWindow::HandleEvent first so
     embedded children/focus work. Only SE_KEY press events (evValue2 != 0)
     are handled here. When left mouse button (K_MOUSE1) is pressed and no
     ball is in play (ballsInPlay==0), serves a new ball: CreateNewBall(),
     makes it visible, positions at paddle->ent->position.x + 48 (paddle
     center) and y=430, sets velocity (ballSpeed, -2*ballSpeed), normalizes
     and scales by ballSpeed (upward-right serve). Other keys/events return
     base result. Affects only mini-game controls/serve.
[RU] idGameBustOutWindow::HandleEvent: обработчик ввода GUI для окна автомата.
     Читает key=event->evValue, сначала вызывает idWindow::HandleEvent для
     фокуса/вложенных детей. Обрабатывает только нажатия SE_KEY (evValue2 != 0).
     При нажатии левой кнопки мыши (K_MOUSE1) и отсутствии мяча в игре
     (ballsInPlay==0) подаёт новый мяч: CreateNewBall(), делает видимым, ставит
     в paddle->ent->position.x + 48 (центр платформы) и y=430, задаёт скорость
     (ballSpeed, -2*ballSpeed), нормализует и умножает на ballSpeed (подача
     вверх-вправо). Остальные клавиши/события возвращают результат базы.
     Влияет только на управление/подачу мини-игры.
@param event [EN] Input system event / [RU] Событие системы ввода
@param updateVisuals [EN] Output redraw flag / [RU] Выходной флаг перерисовки
@return [EN] Command string from base handler / [RU] Строка команды базового обработчика
================
*/
const char *idGameBustOutWindow::HandleEvent(const sysEvent_t *event, bool *updateVisuals) {
	// [EN] Local int: event key/value field for quick checks. / [RU] Локальный int: поле ключа/значения события.
	int key = event->evValue;

	// need to call this to allow proper focus and capturing on embedded children
	// [EN] Existing comment above translated: call base idWindow handler so focus and mouse capture work for embedded children. / [RU] Перевод комментария выше: вызвать базовый idWindow, чтобы работали фокус и захват мыши у вложенных детей.
	const char *ret = idWindow::HandleEvent(event, updateVisuals);

	// [EN] Keyboard/mouse key event? / [RU] Событие клавиши/кнопки?
	if ( event->evType == SE_KEY ) {

		// [EN] Ignore key release (evValue2 == 0)? / [RU] Игнорировать отпускание (evValue2 == 0)?
		if ( !event->evValue2 ) {
			// [EN] Return base result for release. / [RU] Вернуть базовый результат для отпускания.
			return ret;
		}
		// [EN] Left mouse button click? / [RU] Клик левой кнопкой мыши?
		if ( key == K_MOUSE1) {
			// Mouse was clicked
			// [EN] Existing comment "Mouse was clicked" translated: serve new ball only when none in play. / [RU] Перевод комментария «Mouse was clicked»: подавать новый мяч только когда в игре мячей нет.
			if ( ballsInPlay == 0 ) {
				// [EN] Allocate hidden new ball sprite and count it in ballsInPlay. / [RU] Создать скрытый новый мяч и учесть его в ballsInPlay.
				BOEntity *ball = CreateNewBall();

				// [EN] Make new ball visible. / [RU] Показать новый мяч.
				ball->SetVisible( true );
				// [EN] Place ball at paddle center X (48 = half paddle width). / [RU] Поместить мяч в центр платформы по X (48 = половина ширины).
				ball->position.x = paddle->ent->position.x + 48.f;
				// [EN] Place ball above paddle at Y=430. / [RU] Поместить мяч над платформой на Y=430.
				ball->position.y = 430.f;

				// [EN] Initial serve velocity X = ball speed. / [RU] Начальная скорость подачи X = скорость мяча.
				ball->velocity.x = ballSpeed;
				// [EN] Initial serve velocity Y = -2*ball speed (upward). / [RU] Начальная скорость подачи Y = -2*скорость (вверх).
				ball->velocity.y = -ballSpeed*2.f;
				// [EN] Normalize serve direction. / [RU] Нормализовать направление подачи.
				ball->velocity.NormalizeFast();
				// [EN] Scale normalized direction to ballSpeed. / [RU] Масштабировать направление до ballSpeed.
				ball->velocity *= ballSpeed;
			}
		// [EN] Non-mouse key: do not handle, return base result. / [RU] Не мышь: не обрабатывать, вернуть результат базы.
		} else {
			// [EN] Return result for other keys. / [RU] Вернуть результат для других клавиш.
			return ret;
		}
	}

	// [EN] Return base command string. / [RU] Вернуть строку команды базового обработчика.
	return ret;
}

/*
=============================
idGameBustOutWindow::ParseInternalVar
=============================
*/
/*
================
[EN] idGameBustOutWindow::ParseInternalVar: parses custom .gui variables of
     this window before falling back to idWindow: boolean flags gamerunning,
     onFire, onContinue, onNewGame, onNewLevel (via src->ParseBool), and
     numLevels (via ParseInt which triggers LoadBoardFiles to read level TGA
     images). Lets .gui file configure/start the mini-game; unknown names
     delegate to base parser.
[RU] idGameBustOutWindow::ParseInternalVar: разбирает собственные переменные
     .gui этого окна перед делегированием idWindow: bool-флаги gamerunning,
     onFire, onContinue, onNewGame, onNewLevel (src->ParseBool) и numLevels
     (ParseInt, запускает LoadBoardFiles для чтения TGA уровней). Позволяет
     .gui настроить/запустить мини-игру; неизвестные имена — в базовый парсер.
@param _name [EN] Variable name / [RU] Имя переменной
@param src [EN] Parser positioned at value / [RU] Парсер на значении
@return [EN] true if variable handled / [RU] true, если переменная обработана
================
*/
bool idGameBustOutWindow::ParseInternalVar(const char *_name, idParser *src) {
	// [EN] Variable "gamerunning"? / [RU] Переменная "gamerunning"?
	if ( idStr::Icmp(_name, "gamerunning") == 0 ) {
		// [EN] Parse boolean into gamerunning. / [RU] Разобрать bool в gamerunning.
		gamerunning = src->ParseBool();
		// [EN] Handled. / [RU] Обработано.
		return true;
	}
	// [EN] Variable "onFire"? / [RU] Переменная "onFire"?
	if ( idStr::Icmp(_name, "onFire") == 0 ) {
		// [EN] Parse boolean into onFire. / [RU] Разобрать bool в onFire.
		onFire = src->ParseBool();
		// [EN] Handled. / [RU] Обработано.
		return true;
	}
	// [EN] Variable "onContinue"? / [RU] Переменная "onContinue"?
	if ( idStr::Icmp(_name, "onContinue") == 0 ) {
		// [EN] Parse boolean into onContinue. / [RU] Разобрать bool в onContinue.
		onContinue = src->ParseBool();
		// [EN] Handled. / [RU] Обработано.
		return true;
	}
	// [EN] Variable "onNewGame"? / [RU] Переменная "onNewGame"?
	if ( idStr::Icmp(_name, "onNewGame") == 0 ) {
		// [EN] Parse boolean into onNewGame. / [RU] Разобрать bool в onNewGame.
		onNewGame = src->ParseBool();
		// [EN] Handled. / [RU] Обработано.
		return true;
	}
	// [EN] Variable "onNewLevel"? / [RU] Переменная "onNewLevel"?
	if ( idStr::Icmp(_name, "onNewLevel") == 0 ) {
		// [EN] Parse boolean into onNewLevel. / [RU] Разобрать bool в onNewLevel.
		onNewLevel = src->ParseBool();
		// [EN] Handled. / [RU] Обработано.
		return true;
	}
	// [EN] Variable "numLevels"? / [RU] Переменная "numLevels"?
	if ( idStr::Icmp(_name, "numLevels") == 0 ) {
		// [EN] Parse integer level count. / [RU] Разобрать целое число уровней.
		numLevels = src->ParseInt();

		// Load all the level images
		// [EN] Existing comment "Load all the level images" translated: load/cache TGA boards for configured levels. / [RU] Перевод комментария «Load all the level images»: загрузить/кэшировать TGA доски для заданных уровней.
		LoadBoardFiles();
		// [EN] Handled. / [RU] Обработано.
		return true;
	}

	// [EN] Not a custom variable: delegate to idWindow parser. / [RU] Не своя переменная: передать парсеру idWindow.
	return idWindow::ParseInternalVar(_name, src);
}

/*
=============================
idGameBustOutWindow::GetWinVarByName
=============================
*/
/*
================
[EN] idGameBustOutWindow::GetWinVarByName: resolves GUI script variables of
     this window: gamerunning, onFire, onContinue, onNewGame, onNewLevel return
     pointers to corresponding idWinVar members so .gui can read/write them;
     any other name delegates to idWindow::GetWinVarByName (with winLookup and
     owner passed through). Lets scripts/buttons drive the mini-game flags.
[RU] idGameBustOutWindow::GetWinVarByName: находит переменные скриптов GUI:
     gamerunning, onFire, onContinue, onNewGame, onNewLevel возвращают указатели
     на соответствующие idWinVar, чтобы .gui мог их читать/писать; остальные
     имена — в idWindow::GetWinVarByName (с передачей winLookup и owner).
     Позволяет скриптам/кнопкам управлять флагами мини-игры.
@param _name [EN] Requested variable name / [RU] Имя переменной
@param winLookup [EN] Lookup mode flag / [RU] Флаг режима поиска
@param owner [EN] Optional output owner window / [RU] Необязательный выходной владелец
@return [EN] WinVar pointer or base lookup result / [RU] Указатель WinVar или результат базы
================
*/
idWinVar *idGameBustOutWindow::GetWinVarByName(const char *_name, bool winLookup, drawWin_t** owner) {
	// [EN] Local pointer: resolved custom variable or NULL. / [RU] Локальный указатель: найденная переменная или NULL.
	idWinVar *retVar = NULL;

	// [EN] Requested gamerunning? / [RU] Запрошен gamerunning?
	if ( idStr::Icmp(_name, "gamerunning") == 0 ) {
		// [EN] Point to gamerunning WinVar. / [RU] Указать на WinVar gamerunning.
		retVar = &gamerunning;
	// [EN] Requested onFire? / [RU] Запрошен onFire?
	} else 	if ( idStr::Icmp(_name, "onFire") == 0 ) {
		// [EN] Point to onFire WinVar. / [RU] Указать на WinVar onFire.
		retVar = &onFire;
	// [EN] Requested onContinue? / [RU] Запрошен onContinue?
	} else 	if ( idStr::Icmp(_name, "onContinue") == 0 ) {
		// [EN] Point to onContinue WinVar. / [RU] Указать на WinVar onContinue.
		retVar = &onContinue;
	// [EN] Requested onNewGame? / [RU] Запрошен onNewGame?
	} else 	if ( idStr::Icmp(_name, "onNewGame") == 0 ) {
		// [EN] Point to onNewGame WinVar. / [RU] Указать на WinVar onNewGame.
		retVar = &onNewGame;
	// [EN] Requested onNewLevel? / [RU] Запрошен onNewLevel?
	} else 	if ( idStr::Icmp(_name, "onNewLevel") == 0 ) {
		// [EN] Point to onNewLevel WinVar. / [RU] Указать на WinVar onNewLevel.
		retVar = &onNewLevel;
	}

	// [EN] Found custom variable? / [RU] Своя переменная найдена?
	if(retVar) {
		// [EN] Return custom WinVar pointer. / [RU] Вернуть указатель своей WinVar.
		return retVar;
	}

	// [EN] Otherwise delegate lookup to idWindow. / [RU] Иначе делегировать поиск в idWindow.
	return idWindow::GetWinVarByName(_name, winLookup, owner);
}

/*
=============================
idGameBustOutWindow::PostParse
=============================
*/
/*
================
[EN] idGameBustOutWindow::PostParse: called after parsing the window
     definition; simply delegates to idWindow::PostParse() and adds no extra
     logic in this stock implementation. Setup/parsing side only.
[RU] idGameBustOutWindow::PostParse: вызывается после разбора описания окна;
     просто делегирует idWindow::PostParse() и не добавляет логики в оригинале.
     Только этап разбора/настройки.
================
*/
void idGameBustOutWindow::PostParse() {
	// [EN] Run base window post-parse logic. / [RU] Выполнить базовую пост-обработку окна.
	idWindow::PostParse();
}

/*
=============================
idGameBustOutWindow::Draw
=============================
*/
/*
================
[EN] idGameBustOutWindow::Draw: per-frame draw callback of the window.
     Calls UpdateGame() first so mini-game logic advances every rendered
     frame, then draws all BOEntity sprites in reverse list order through
     entities[i]->Draw(dc) (ball/paddle/bricks/power-ups). Parameters time,x,y
     are unused here. Produces the visible arcade screen.
[RU] idGameBustOutWindow::Draw: покадровый колбэк отрисовки окна. Сначала
     вызывает UpdateGame(), чтобы логика мини-игры шла каждый отрисованный
     кадр, затем рисует все спрайты BOEntity в обратном порядке списка через
     entities[i]->Draw(dc) (мяч/платформа/кирпичи/бонусы). Параметры time,x,y
     здесь не используются. Создаёт видимый экран автомата.
@param time [EN] Current GUI time ms (unused) / [RU] Время GUI в мс (не используется)
@param x [EN] Window X (unused) / [RU] X окна (не используется)
@param y [EN] Window Y (unused) / [RU] Y окна (не используется)
================
*/
void idGameBustOutWindow::Draw(int time, float x, float y) {
	// [EN] Local int loop index. / [RU] Локальный int-индекс цикла.
	int i;

	//Update the game every frame before drawing
	// [EN] Existing comment above translated: advance the BustOut simulation every frame before drawing sprites. / [RU] Перевод комментария выше: продвигать симуляцию BustOut каждый кадр до отрисовки спрайтов.
	UpdateGame();

	// [EN] Draw sprites back-to-front (reverse entity order). / [RU] Рисовать спрайты сзади наперёд (обратный порядок entities).
	for( i = entities.Num()-1; i >= 0; i-- ) {
		// [EN] Draw sprite i using device context. / [RU] Нарисовать спрайт i через контекст устройства.
		entities[i]->Draw(dc);
	}
}

/*
=============================
idGameBustOutWindow::Activate
=============================
*/
/*
================
[EN] idGameBustOutWindow::Activate: window activation callback; in this
     stock implementation always returns an empty command string and changes
     no state. Exists to satisfy idWindow interface.
[RU] idGameBustOutWindow::Activate: колбэк активации окна; в оригинале всегда
     возвращает пустую строку команды и не меняет состояние. Нужен для
     интерфейса idWindow.
@param activate [EN] True when window opens / [RU] true при открытии окна
@return [EN] Empty string / [RU] Пустая строка
================
*/
const char *idGameBustOutWindow::Activate(bool activate) {
	// [EN] No command on activation. / [RU] Нет команды при активации.
	return "";
}


/*
=============================
idGameBustOutWindow::UpdateScore
=============================
*/
/*
================
[EN] idGameBustOutWindow::UpdateScore: updates game-over/level/score state
     and GUI strings. If gameOver is true, sends named event "GameOver" and
     returns immediately. If numBricks==0 (all bricks broken) calls ClearBalls()
     and sends named event "levelComplete". If gameScore >= nextBallScore:
     increments ballsRemaining, sends "extraBall", plays "arcade_extraball" on
     S_UNIQUE_CHANNEL and advances nextBallScore by 10000. Finally sets GUI
     state strings player_score, balls_remaining, current_level and
     next_ball_score for .gui status display. Controls mini-game progression.
[RU] idGameBustOutWindow::UpdateScore: обновляет состояние game over/уровня/
     счёта и строки GUI. При gameOver шлёт именованное событие "GameOver" и
     сразу выходит. При numBricks==0 (все кирпичи разбиты) вызывает ClearBalls()
     и шлёт событие "levelComplete". Если gameScore >= nextBallScore:
     увеличивает ballsRemaining, шлёт "extraBall", играет "arcade_extraball" на
     S_UNIQUE_CHANNEL и повышает nextBallScore на 10000. В конце задаёт строки
     состояния GUI player_score, balls_remaining, current_level и
     next_ball_score для отображения в .gui. Управляет прогрессом мини-игры.
================
*/
void idGameBustOutWindow::UpdateScore() {

	// [EN] Game over state? / [RU] Состояние game over?
	if ( gameOver ) {
		// [EN] Notify GUI script of GameOver. / [RU] Уведомить скрипт GUI о GameOver.
		gui->HandleNamedEvent( "GameOver" );
		// [EN] Stop score update after GameOver event. / [RU] Прекратить обновление счёта после GameOver.
		return;
	}

	// Check for level progression
	// [EN] Existing comment "Check for level progression" translated: all bricks destroyed? / [RU] Перевод комментария «Check for level progression»: все кирпичи уничтожены?
	if ( numBricks == 0 ) {
		// [EN] Remove active balls when level complete. / [RU] Убрать активные мячи при завершении уровня.
		ClearBalls();

		// [EN] Notify GUI script levelComplete. / [RU] Уведомить скрипт GUI о levelComplete.
		gui->HandleNamedEvent( "levelComplete" );
	}

	// Check for new ball score
	// [EN] Existing comment "Check for new ball score" translated: reached extra-ball threshold? / [RU] Перевод комментария «Check for new ball score»: достигнут порог доп. мяча?
	if ( gameScore >= nextBallScore ) {
		// [EN] Award one extra ball/life. / [RU] Начислить один дополнительный мяч/жизнь.
		ballsRemaining++;
		// [EN] Notify GUI script extraBall. / [RU] Уведомить скрипт GUI о extraBall.
		gui->HandleNamedEvent( "extraBall" );

		// Play sound
		// [EN] Existing comment "Play sound" translated: play extra-ball sound on dedicated channel. / [RU] Перевод комментария «Play sound»: проиграть звук доп. мяча на выделенном канале.
		session->sw->PlayShaderDirectly( "arcade_extraball", S_UNIQUE_CHANNEL );

		// [EN] Next extra ball threshold +10000 points. / [RU] Следующий порог доп. мяча +10000 очков.
		nextBallScore = gameScore + 10000;
	}

	// [EN] Update GUI state string player_score. / [RU] Обновить строку GUI player_score.
	gui->SetStateString( "player_score", va("%i", gameScore ) );
	// [EN] Update GUI state string balls_remaining. / [RU] Обновить строку GUI balls_remaining.
	gui->SetStateString( "balls_remaining", va("%i", ballsRemaining ) );
	// [EN] Update GUI state string current_level. / [RU] Обновить строку GUI current_level.
	gui->SetStateString( "current_level", va("%i", currentLevel ) );
	// [EN] Update GUI state string next_ball_score. / [RU] Обновить строку GUI next_ball_score.
	gui->SetStateString( "next_ball_score", va("%i", nextBallScore ) );
}

/*
=============================
idGameBustOutWindow::ClearBoard
=============================
*/
/*
================
[EN] idGameBustOutWindow::ClearBoard: clears the board before loading a new
     level/reset. Clears power-ups, resets ballHitCeiling=false, then for each
     of 12 board rows marks every brick's sprite ent->removed=true (so
     UpdateGame deletes sprites) and deletes all BOBrick objects of the row via
     board[i].DeleteContents(true). Stock note: numBricks is not reset here;
     callers (ResetGameState) must zero it before adding new bricks.
[RU] idGameBustOutWindow::ClearBoard: очищает доску перед новым уровнем/сбросом.
     Убирает бонусы, сбрасывает ballHitCeiling=false, затем для каждого из 12
     рядов помечает спрайты кирпичей ent->removed=true (UpdateGame их удалит) и
     удаляет объекты BOBrick ряда через board[i].DeleteContents(true).
     Примечание: numBricks здесь не сбрасывается; вызывающий (ResetGameState)
     должен обнулить его до добавления новых кирпичей.
================
*/
void idGameBustOutWindow::ClearBoard( void ) {
	// [EN] Local ints: row and brick loop indices. / [RU] Локальные int: индексы рядов и кирпичей.
	int i,j;

	// [EN] Remove active power-up sprites/list entries. / [RU] Убрать активные бонусы из списка.
	ClearPowerups();

	// [EN] Reset ceiling-hit speed-up flag. / [RU] Сбросить флаг ускорения от потолка.
	ballHitCeiling = false;

	// [EN] Loop over all board rows. / [RU] Цикл по всем рядам доски.
	for ( i=0; i<BOARD_ROWS; i++ ) {
		// [EN] Loop over bricks in row i. / [RU] Цикл по кирпичам ряда i.
		for ( j=0; j<board[i].Num(); j++ ) {

			// [EN] Local pointer: brick j in row i. / [RU] Локальный указатель: кирпич j ряда i.
			BOBrick *brick = board[i][j];
			// [EN] Mark brick sprite for removal by UpdateGame cleanup. / [RU] Пометить спрайт кирпича на удаление в UpdateGame.
			brick->ent->removed = true;
		}

		// [EN] Delete all BOBrick objects in row i. / [RU] Удалить все объекты BOBrick ряда i.
		board[i].DeleteContents( true );
	}
}

/*
=============================
idGameBustOutWindow::ClearPowerups
=============================
*/
/*
================
[EN] idGameBustOutWindow::ClearPowerups: removes every active falling
     power-up from powerUps list: marks first sprite removed=true (so
     UpdateGame deletes entity) and removes index 0 until list is empty.
     Sprites stay in entities until next cleanup; affects only bonuses.
[RU] idGameBustOutWindow::ClearPowerups: убирает все активные падающие бонусы
     из списка powerUps: помечает первый спрайт removed=true (UpdateGame
     удалит сущность) и удаляет индекс 0, пока список не опустеет. Спрайты
     остаются в entities до очистки; влияет только на бонусы.
================
*/
void idGameBustOutWindow::ClearPowerups( void ) {
	// [EN] Repeat until no active power-ups. / [RU] Повторять, пока есть активные бонусы.
	while ( powerUps.Num() ) {
		// [EN] Mark first power-up sprite removed. / [RU] Пометить первый спрайт бонуса на удаление.
		powerUps[0]->removed = true;
		// [EN] Remove first power-up from list. / [RU] Удалить первый бонус из списка.
		powerUps.RemoveIndex( 0 );
	}
}

/*
=============================
idGameBustOutWindow::ClearBalls
=============================
*/
/*
================
[EN] idGameBustOutWindow::ClearBalls: removes all active balls from `balls`
     list (marks each first ball removed=true and removes index 0) and resets
     ballsInPlay=0. Sprites remain in entities until UpdateGame cleanup.
     Used on level completion and when restarting a game/reset.
[RU] idGameBustOutWindow::ClearBalls: убирает все активные мячи из списка
     `balls` (помечает первый removed=true и удаляет индекс 0) и сбрасывает
     ballsInPlay=0. Спрайты остаются в entities до очистки в UpdateGame.
     Используется при завершении уровня и сбросе/перезапуске игры.
================
*/
void idGameBustOutWindow::ClearBalls( void ) {
	// [EN] Repeat until balls list empty. / [RU] Повторять, пока список мячей не пуст.
	while ( balls.Num() ) {
		// [EN] Mark first ball sprite removed. / [RU] Пометить первый спрайт мяча на удаление.
		balls[0]->removed = true;
		// [EN] Remove first ball from list. / [RU] Удалить первый мяч из списка.
		balls.RemoveIndex( 0 );
	}

	// [EN] Reset active ball counter to zero. / [RU] Сбросить счётчик активных мячей в ноль.
	ballsInPlay = 0;
}

/*
=============================
idGameBustOutWindow::LoadBoardFiles
=============================
*/
/*
================
[EN] idGameBustOutWindow::LoadBoardFiles: lazily loads/caches level board
     images once (returns if boardDataLoaded). Allocates levelBoardData of
     size boardSize(9*12*4 bytes RGBA) * numLevels. For each level i builds
     filename "guis/assets/bustout/level<i+1>.tga", loads with R_LoadImage;
     if image present warns unless dimensions are exactly 9x12 (w x h),
     copies 432-byte pixel block into cache slot and frees loaded pic. Marks
     boardDataLoaded=true. Note: if image is missing cache slot stays
     uninitialized/whatever Mem_Alloc returned (stock quirk). Board colors/
     alpha encode bricks and power-ups used by SetCurrentBoard.
[RU] idGameBustOutWindow::LoadBoardFiles: лениво загружает/кэширует картинки
     уровней один раз (выходит при boardDataLoaded). Выделяет levelBoardData
     размером boardSize(9*12*4 байт RGBA) * numLevels. Для каждого уровня i
     строит имя "guis/assets/bustout/level<i+1>.tga", грузит через R_LoadImage;
     если картинка есть — предупреждает, если размер не ровно 9x12 (w x h),
     копирует 432-байтный блок пикселей в слот кэша и освобождает pic. Ставит
     boardDataLoaded=true. Примечание: если картинки нет, слот остаётся
     неинициализированным/каким дал Mem_Alloc (особенность оригинала). Цвета/
     альфа кодируют кирпичи и бонусы для SetCurrentBoard.
================
*/
void idGameBustOutWindow::LoadBoardFiles( void ) {
	// [EN] Local int level loop index. / [RU] Локальный int-индекс уровня.
	int i;
	// [EN] Local ints: loaded image width and height. / [RU] Локальные int: ширина и высота загруженной картинки.
	int w,h;
	// [EN] Local timestamp of image file (loader output). / [RU] Локальная метка времени файла изображения (выход загрузчика).
	ID_TIME_T time;
	// [EN] Local int: bytes per 9x12 RGBA board (432). / [RU] Локальный int: байт на доску 9x12 RGBA (432).
	int boardSize;
	// [EN] Local pointer: destination slot in levelBoardData cache. / [RU] Локальный указатель: слот назначения в кэше levelBoardData.
	byte *currentBoard;

	// [EN] Cache already loaded? / [RU] Кэш уже загружен?
	if ( boardDataLoaded ) {
		// [EN] Skip reloading. / [RU] Пропустить повторную загрузку.
		return;
	}

	// [EN] Compute RGBA board size 9*12*4 bytes. / [RU] Вычислить размер RGBA-доски 9*12*4 байт.
	boardSize = 9 * 12 * 4;
	// [EN] Allocate cache for all numLevels boards. / [RU] Выделить кэш для всех numLevels досок.
	levelBoardData = (byte*)Mem_Alloc( boardSize * numLevels );

	// [EN] Start writing at first cache slot. / [RU] Начать запись с первого слота кэша.
	currentBoard = levelBoardData;

	// [EN] Loop over configured levels. / [RU] Цикл по заданным уровням.
	for ( i=0; i<numLevels; i++ ) {
		// [EN] Local pointer: pixels returned by image loader. / [RU] Локальный указатель: пиксели от загрузчика изображений.
		byte *pic;
		// [EN] Build base path "guis/assets/bustout/level". / [RU] Начать путь "guis/assets/bustout/level".
		idStr	name = "guis/assets/bustout/level";
		// [EN] Append 1-based level number. / [RU] Добавить номер уровня с 1.
		name += (i+1);
		// [EN] Append ".tga" extension. / [RU] Добавить расширение ".tga".
		name += ".tga";

		// [EN] Load TGA image into pic with width/height/time (not as cube map). / [RU] Загрузить TGA в pic с размерами/временем (не cube map).
		R_LoadImage( name, &pic, &w, &h, &time, false );

		// [EN] Image loaded successfully? / [RU] Изображение успешно загружено?
		if ( pic != NULL ) {
			// [EN] Wrong dimensions (must be 9x12)? / [RU] Неверные размеры (должно быть 9x12)?
			if ( w != 9 || h != 12 ) {
				// [EN] Warn level designer about bad board image size. / [RU] Предупредить о неверном размере картинки доски.
				common->DWarning( "Hell Bust-Out level image not correct dimensions! (%d x %d)", w, h );
			}

			// [EN] Copy 9x12 RGBA pixels into cache slot. / [RU] Скопировать 9x12 RGBA пиксели в слот кэша.
			memcpy( currentBoard, pic, boardSize );
			// [EN] Free loader image buffer. / [RU] Освободить буфер загруженного изображения.
			Mem_Free(pic);
		}

		// [EN] Advance cache pointer to next board slot. / [RU] Сдвинуть указатель кэша на следующую доску.
		currentBoard += boardSize;
	}

	// [EN] Mark board cache loaded. / [RU] Пометить кэш досок загруженным.
	boardDataLoaded = true;
}

/*
=============================
idGameBustOutWindow::SetCurrentBoard
=============================
*/
/*
================
[EN] idGameBustOutWindow::SetCurrentBoard: builds the current brick grid
     from the cached level image. Computes realLevel = (currentLevel-1) %
     numLevels, boardSize 432 and pointer into levelBoardData. Layout: 12 rows
     (by starts 24, stepy=256/12), 9 columns (bx starts 11, stepx=619/9);
     pixel index row-major (j*9*4 + i*4) in RGBA bytes. For every pixel with
     non-zero alpha: creates BOEntity(this) and BOBrick(bent,bx,by,stepx,stepy)
     (registers sprite in entities), sets sprite RGB from pixel bytes /255 with
     alpha 1, reads original alpha/255 into pType: if 0<pType<1 it encodes a
     power-up: pType<0.5 => POWERUP_BIGPADDLE, else POWERUP_MULTIBALL (normal
     opaque alpha=255 leaves NONE), appends brick to board[j], increments
     numBricks; advances bx, then by per row. Note numBricks is incremented,
     not reset, here (callers reset when starting fresh).
[RU] idGameBustOutWindow::SetCurrentBoard: строит сетку кирпичей из кэша
     картинки уровня. Считает realLevel = (currentLevel-1) % numLevels,
     boardSize 432 и указатель в levelBoardData. Раскладка: 12 рядов (by с 24,
     stepy=256/12), 9 колонок (bx с 11, stepx=619/9); индекс пикселя построчный
     (j*9*4 + i*4) в RGBA-байтах. Для каждого пикселя с ненулевой альфой:
     создаёт BOEntity(this) и BOBrick(bent,bx,by,stepx,stepy) (регистрирует
     спрайт в entities), ставит RGB спрайта из байтов/255 с альфой 1, читает
     исходную альфу/255 в pType: при 0<pType<1 она кодирует бонус: pType<0.5 =>
     POWERUP_BIGPADDLE, иначе POWERUP_MULTIBALL (обычная альфа 255 даёт NONE),
     добавляет кирпич в board[j], увеличивает numBricks; сдвигает bx, затем by
     на ряд. Примечание: numBricks здесь увеличивается, а не сбрасывается
     (сброс делают вызывающие при старте новой партии).
================
*/
void idGameBustOutWindow::SetCurrentBoard( void ) {
	// [EN] Local ints: column/row loops. / [RU] Локальные int: циклы колонок/рядов.
	int i,j;
	// [EN] Local int: level index mapped modulo numLevels. / [RU] Локальный int: индекс уровня по модулю numLevels.
	int realLevel = ((currentLevel-1) % numLevels);
	// [EN] Local int: bytes per board. / [RU] Локальный int: байт на доску.
	int boardSize;
	// [EN] Local pointer: bytes of current board image. / [RU] Локальный указатель: байты картинки текущей доски.
	byte *currentBoard;
	// [EN] Local float: starting X of first brick column in GUI units. / [RU] Локальный float: начальный X первой колонки кирпичей.
	float	bx = 11.f;
	// [EN] Local float: starting Y of first brick row. / [RU] Локальный float: начальный Y первого ряда кирпичей.
	float	by = 24.f;
	// [EN] Local float: horizontal step between 9 columns. / [RU] Локальный float: шаг по X между 9 колонками.
	float	stepx = 619.f / 9.f;
	// [EN] Local float: vertical step between 12 rows. / [RU] Локальный float: шаг по Y между 12 рядами.
	float	stepy = ( 256 / 12.f );

	// [EN] Size of one RGBA board in bytes. / [RU] Размер одной RGBA-доски в байтах.
	boardSize = 9 * 12 * 4;
	// [EN] Point to selected level's cached RGBA bytes. / [RU] Указать на RGBA-байты выбранного уровня в кэше.
	currentBoard = levelBoardData + ( realLevel * boardSize );

	// [EN] Loop over 12 board rows. / [RU] Цикл по 12 рядам доски.
	for ( j=0; j<BOARD_ROWS; j++ ) {
		// [EN] Reset column X at start of each row. / [RU] Сбросить X колонки в начало каждого ряда.
		bx = 11.f;

		// [EN] Loop over 9 columns. / [RU] Цикл по 9 колонкам.
		for ( i=0; i<9; i++ ) {
			// [EN] Byte offset of pixel (i,j) in RGBA image. / [RU] Байтовое смещение пикселя (i,j) в RGBA-картинке.
			int pixelindex = (j*9*4) + (i*4);

			// [EN] Non-zero alpha: brick exists at this cell? / [RU] Ненулевая альфа: в клетке есть кирпич?
			if ( currentBoard[pixelindex + 3] ) {
				// [EN] Local color: RGB from level image, alpha forced 1. / [RU] Локальный цвет: RGB из картинки уровня, альфа = 1.
				idVec4 bcolor;
				// [EN] Local float: normalized alpha used to encode power-up type. / [RU] Локальный float: нормированная альфа, кодирующая тип бонуса.
				float pType = 0.f;

				// [EN] Allocate sprite for this brick. / [RU] Выделить спрайт для кирпича.
				BOEntity *bent = new BOEntity( this );
				// [EN] Create brick at cell position/size; registers sprite in entities. / [RU] Создать кирпич в позиции/размере клетки; регистрирует спрайт в entities.
				BOBrick *brick = new BOBrick( bent, bx, by, stepx, stepy );

				// [EN] Red = pixel R / 255. / [RU] Красный = пиксель R / 255.
				bcolor.x = currentBoard[pixelindex + 0] / 255.f;
				// [EN] Green = pixel G / 255. / [RU] Зелёный = пиксель G / 255.
				bcolor.y = currentBoard[pixelindex + 1] / 255.f;
				// [EN] Blue = pixel B / 255. / [RU] Синий = пиксель B / 255.
				bcolor.z = currentBoard[pixelindex + 2] / 255.f;
				// [EN] Force sprite alpha opaque. / [RU] Принудительно сделать альфу спрайта непрозрачной.
				bcolor.w = 1.f;
				// [EN] Apply image color to brick sprite. / [RU] Применить цвет картинки к спрайту кирпича.
				brick->SetColor( bcolor );

				// [EN] Read normalized alpha (power-up encoding). / [RU] Прочитать нормированную альфу (кодирование бонуса).
				pType = currentBoard[pixelindex + 3] / 255.f;
				// [EN] Partial alpha strictly between 0 and 1 means special power-up brick? / [RU] Частичная альфа строго между 0 и 1 — кирпич с бонусом?
				if ( pType > 0.f && pType < 1.f ) {
					// [EN] Lower half of alpha range encodes big paddle? / [RU] Нижняя половина диапазона альфы — большая платформа?
					if ( pType < 0.5f ) {
						// [EN] This brick drops BIGPADDLE power-up. / [RU] Кирпич роняет бонус BIGPADDLE.
						brick->powerup = POWERUP_BIGPADDLE;
					// [EN] Upper half encodes multiball. / [RU] Верхняя половина — multiball.
					} else {
						// [EN] This brick drops MULTIBALL power-up. / [RU] Кирпич роняет бонус MULTIBALL.
						brick->powerup = POWERUP_MULTIBALL;
					}
				}

				// [EN] Append brick to current row list. / [RU] Добавить кирпич в список текущего ряда.
				board[j].Append( brick );
				// [EN] Count one more remaining brick. / [RU] Учесть ещё один оставшийся кирпич.
				numBricks++;
			}

			// [EN] Advance to next column X. / [RU] Перейти к следующей колонке X.
			bx += stepx;
		}

		// [EN] Advance to next row Y. / [RU] Перейти к следующему ряду Y.
		by += stepy;
	}
}

/*
=============================
idGameBustOutWindow::CreateNewBall
=============================
*/
/*
================
[EN] idGameBustOutWindow::CreateNewBall: creates a hidden ball sprite:
     new BOEntity(this) at position (300,416), material "game/bustout/ball",
     size BALL_RADIUS*2 x BALL_RADIUS*2 (24x24), visible=false. Increments
     ballsInPlay, appends sprite to non-owning balls list and to owning
     entities list (which draws/deletes it), returns sprite. Caller sets
     position/velocity and shows it when serving or spawning multiball.
[RU] idGameBustOutWindow::CreateNewBall: создаёт скрытый спрайт мяча:
     new BOEntity(this) в позиции (300,416), материал "game/bustout/ball",
     размер BALL_RADIUS*2 x BALL_RADIUS*2 (24x24), visible=false. Увеличивает
     ballsInPlay, добавляет спрайт в список balls (без владения) и в entities
     (рисует/удаляет), возвращает спрайт. Вызывающий задаёт позицию/скорость и
     показывает мяч при подаче или multiball.
@return [EN] New ball sprite / [RU] Новый спрайт мяча
================
*/
BOEntity * idGameBustOutWindow::CreateNewBall( void ) {
	// [EN] Local pointer: new ball sprite. / [RU] Локальный указатель: новый спрайт мяча.
	BOEntity *ball;

	// [EN] Allocate ball sprite owned by this window. / [RU] Выделить спрайт мяча окна.
	ball = new BOEntity( this );
	// [EN] Default ball X position. / [RU] Позиция мяча X по умолчанию.
	ball->position.x = 300.f;
	// [EN] Default ball Y position. / [RU] Позиция мяча Y по умолчанию.
	ball->position.y = 416.f;
	// [EN] Use ball material. / [RU] Использовать материал мяча.
	ball->SetMaterial( "game/bustout/ball" );
	// [EN] Set ball sprite diameter to 2*BALL_RADIUS. / [RU] Задать диаметр спрайта 2*BALL_RADIUS.
	ball->SetSize( BALL_RADIUS*2.f, BALL_RADIUS*2.f );
	// [EN] Hide ball until served/shown. / [RU] Скрыть мяч до подачи/показа.
	ball->SetVisible( false );

	// [EN] Count new ball as active. / [RU] Учесть новый мяч как активный.
	ballsInPlay++;

	// [EN] Add ball to active balls list. / [RU] Добавить мяч в список активных мячей.
	balls.Append( ball );
	// [EN] Add ball sprite to window entities list for drawing/deletion. / [RU] Добавить спрайт мяча в entities окна для отрисовки/удаления.
	entities.Append( ball );

	// [EN] Return new hidden ball sprite. / [RU] Вернуть новый скрытый спрайт мяча.
	return ball;
}

/*
=============================
idGameBustOutWindow::CreatePowerup
=============================
*/
/*
================
[EN] idGameBustOutWindow::CreatePowerup: creates a falling bonus sprite at
     the broken brick's position (x,y), with velocity (0,64) downward and
     powerup type copied from brick. Chooses material by type: BIGPADDLE ->
     "game/bustout/powerup_bigpaddle", MULTIBALL -> "game/bustout/powerup_multiball",
     default -> "textures/common/nodraw". Sets size (stock integer division
     619/9 x 256/12 = 68x21), makes visible, appends to powerUps list and
     entities list, returns it. Power-ups fall to the paddle for collection.
[RU] idGameBustOutWindow::CreatePowerup: создаёт падающий бонус в позиции
     разрушенного кирпича (x,y), со скоростью (0,64) вниз и типом из brick.
     Выбирает материал: BIGPADDLE -> "game/bustout/powerup_bigpaddle",
     MULTIBALL -> "game/bustout/powerup_multiball", иначе "textures/common/nodraw".
     Задаёт размер (целочисленное деление 619/9 x 256/12 = 68x21), показывает,
     добавляет в powerUps и entities, возвращает его. Бонусы падают к платформе.
@param brick [EN] Broken brick whose powerup type is dropped / [RU] Разрушенный кирпич, чей бонус выпадает
@return [EN] New power-up sprite / [RU] Новый спрайт бонуса
================
*/
BOEntity * idGameBustOutWindow::CreatePowerup( BOBrick *brick ) {
	// [EN] Allocate power-up sprite bound to window. / [RU] Выделить спрайт бонуса окна.
	BOEntity *powerEnt = new BOEntity( this );

	// [EN] Start at brick left X. / [RU] Начать с левого X кирпича.
	powerEnt->position.x = brick->x;
	// [EN] Start at brick top Y. / [RU] Начать с верхнего Y кирпича.
	powerEnt->position.y = brick->y;
	// [EN] No horizontal velocity. / [RU] Горизонтальная скорость ноль.
	powerEnt->velocity.x = 0.f;
	// [EN] Fall downward at 64 GUI units/s. / [RU] Падать вниз со скоростью 64 ед/с.
	powerEnt->velocity.y = 64.f;

	// [EN] Copy bonus type from brick. / [RU] Скопировать тип бонуса из кирпича.
	powerEnt->powerup = brick->powerup;

	// [EN] Choose sprite material by bonus type. / [RU] Выбрать материал спрайта по типу бонуса.
	switch( powerEnt->powerup ) {
		// [EN] Big paddle bonus case. / [RU] Случай бонуса большая платформа.
		case POWERUP_BIGPADDLE:
			// [EN] Set big-paddle icon material. / [RU] Задать материал иконки bigpaddle.
			powerEnt->SetMaterial( "game/bustout/powerup_bigpaddle" );
			// [EN] Leave switch. / [RU] Выйти из switch.
			break;
		// [EN] Multiball bonus case. / [RU] Случай бонуса multiball.
		case POWERUP_MULTIBALL:
			// [EN] Set multiball icon material. / [RU] Задать материал иконки multiball.
			powerEnt->SetMaterial( "game/bustout/powerup_multiball" );
			// [EN] Leave switch. / [RU] Выйти из switch.
			break;
		// [EN] Unknown/none bonus type. / [RU] Неизвестный/пустой тип бонуса.
		default:
			// [EN] Use invisible nodraw material. / [RU] Использовать невидимый nodraw.
			powerEnt->SetMaterial( "textures/common/nodraw" );
			// [EN] Leave switch. / [RU] Выйти из switch.
			break;
	}

	// [EN] Set power-up size to cell size; note stock integer division 619/9=68 and 256/12=21. / [RU] Задать размер бонуса как клетку; в оригинале целочисленное деление 619/9=68 и 256/12=21.
	powerEnt->SetSize( 619/9, 256/12 );
	// [EN] Make falling bonus visible. / [RU] Показать падающий бонус.
	powerEnt->SetVisible( true );

	// [EN] Add to active power-ups list. / [RU] Добавить в список активных бонусов.
	powerUps.Append( powerEnt );
	// [EN] Add sprite to window entities list. / [RU] Добавить спрайт в entities окна.
	entities.Append( powerEnt );

	// [EN] Return created bonus sprite. / [RU] Вернуть созданный спрайт бонуса.
	return powerEnt;
}

/*
=============================
idGameBustOutWindow::UpdatePowerups
=============================
*/
/*
================
[EN] idGameBustOutWindow::UpdatePowerups: updates falling bonus sprites.
     Iterates powerUps list: if sprite y > 480 (below screen), removes it
     from powerUps list, marks removed=true and continues (stock quirk: loop
     index i then increments, skipping next element after RemoveIndex).
     Otherwise computes sprite center pos and calls paddle->checkCollision(pos,
     velocity); on non-NONE hit applies bonus:
       BIGPADDLE -> bigPaddleTime = gui->GetTime() + 15000 (15 s big paddle);
       MULTIBALL -> creates 2 new balls at balls[0]->position/velocity with
       x velocity shifted -35 then +35, normalized and scaled by ballSpeed,
       visible=true (assumes balls[0] exists).
     Then plays "arcade_powerup" on S_UNIQUE_CHANNEL, removes caught power-up
     from powerUps (same skip quirk) and marks removed=true. Only affects the
     mini-game bonuses/paddle/balls.
[RU] idGameBustOutWindow::UpdatePowerups: обновляет падающие спрайты бонусов.
     Идёт по powerUps: если y > 480 (ниже экрана), удаляет из powerUps, ставит
     removed=true и continue (особенность: индекс i затем растёт, пропуская
     следующий элемент после RemoveIndex). Иначе считает центр спрайта pos и
     вызывает paddle->checkCollision(pos, velocity); при попадании применяет
     бонус:
       BIGPADDLE -> bigPaddleTime = gui->GetTime() + 15000 (15 с большая
       платформа);
       MULTIBALL -> создаёт 2 новых мяча в позиции/скорости balls[0] со
       сдвигом скорости x на -35 и +35, нормализует и масштабирует на ballSpeed,
       visible=true (предполагает наличие balls[0]).
     Затем играет "arcade_powerup" на S_UNIQUE_CHANNEL, удаляет пойманный бонус
     из powerUps (тот же пропуск) и ставит removed=true. Влияет только на
     бонусы/платформу/мячи мини-игры.
================
*/
void idGameBustOutWindow::UpdatePowerups( void ) {
	// [EN] Local vector: sprite center used for paddle collision. / [RU] Локальный вектор: центр спрайта для столкновения с платформой.
	idVec2 pos;

	// [EN] Loop over active power-up sprites. / [RU] Цикл по активным спрайтам бонусов.
	for ( int i=0; i < powerUps.Num(); i++ ) {
		// [EN] Current power-up sprite pointer. / [RU] Указатель на текущий спрайт бонуса.
		BOEntity *pUp = powerUps[i];

		// Check for powerup falling below screen
		// [EN] Existing comment "Check for powerup falling below screen" translated: y > 480 means missed bonus; remove/flag it. / [RU] Перевод комментария «Check for powerup falling below screen»: y > 480 — бонус упущен; удалить/пометить.
		if ( pUp->position.y > 480 ) {

			// [EN] Remove missed power-up from active list (loop index not adjusted: stock skip quirk). / [RU] Удалить упущенный бонус из списка (индекс не сдвигается: особенность пропуска).
			powerUps.RemoveIndex( i );
			// [EN] Mark sprite removed so UpdateGame deletes it. / [RU] Пометить спрайт на удаление в UpdateGame.
			pUp->removed = true;
			// [EN] Continue loop (may skip next due to RemoveIndex). / [RU] Продолжить цикл (может пропустить следующий из-за RemoveIndex).
			continue;
		}

		// Check for the paddle catching a powerup
		// [EN] Existing comment "Check for the paddle catching a powerup" translated: compute sprite center X. / [RU] Перевод комментария «Check for the paddle catching a powerup»: вычислить центр спрайта по X.
		pos.x = pUp->position.x + ( pUp->width / 2 );
		// [EN] Compute sprite center Y. / [RU] Вычислить центр спрайта по Y.
		pos.y = pUp->position.y + ( pUp->height / 2 );

		// [EN] Test center against paddle rectangle. / [RU] Проверить центр относительно прямоугольника платформы.
		collideDir_t collision = paddle->checkCollision( pos, pUp->velocity );
		// [EN] Power-up touched paddle? / [RU] Бонус коснулся платформы?
		if ( collision != COLLIDE_NONE ) {
			// [EN] Local pointer: new ball for multiball. / [RU] Локальный указатель: новый мяч для multiball.
			BOEntity *ball;

			// Give the powerup to the player
			// [EN] Existing comment "Give the powerup to the player" translated: apply effect depending on powerup type. / [RU] Перевод комментария «Give the powerup to the player»: применить эффект по типу бонуса.
			switch( pUp->powerup ) {
				// [EN] Big paddle bonus. / [RU] Бонус большая платформа.
				case POWERUP_BIGPADDLE:
					// [EN] Activate big paddle for 15000 ms from current GUI time. / [RU] Включить большую платформу на 15000 мс от текущего времени GUI.
					bigPaddleTime = gui->GetTime() + 15000;
					// [EN] Done with this case. / [RU] Завершить случай.
					break;
				// [EN] Multiball bonus. / [RU] Бонус multiball.
				case POWERUP_MULTIBALL:
					// Create 2 new balls in the spot of the existing ball
					// [EN] Existing comment above translated: create two additional balls in the current ball's position/velocity. / [RU] Перевод комментария выше: создать два дополнительных мяча в позиции/скорости текущего мяча.
					for ( int b=0; b<2; b++ ) {
						// [EN] Create new hidden ball (increments ballsInPlay). / [RU] Создать новый скрытый мяч (увеличивает ballsInPlay).
						ball = CreateNewBall();
						// [EN] Copy position of first ball balls[0] (assumes it exists). / [RU] Скопировать позицию первого мяча balls[0] (предполагает наличие).
						ball->position = balls[0]->position;
						// [EN] Copy velocity of first ball. / [RU] Скопировать скорость первого мяча.
						ball->velocity = balls[0]->velocity;

						// [EN] First extra ball shifts left. / [RU] Первый доп. мяч сдвигается влево.
						if ( b == 0 ) {
							// [EN] Decrease X velocity by 35. / [RU] Уменьшить скорость X на 35.
							ball->velocity.x -= 35.f;
						// [EN] Second extra ball shifts right. / [RU] Второй доп. мяч сдвигается вправо.
						} else {
							// [EN] Increase X velocity by 35. / [RU] Увеличить скорость X на 35.
							ball->velocity.x += 35.f;
						}
						// [EN] Normalize new ball direction. / [RU] Нормализовать направление нового мяча.
						ball->velocity.NormalizeFast();
						// [EN] Scale velocity to current ballSpeed. / [RU] Масштабировать скорость до ballSpeed.
						ball->velocity *= ballSpeed;

						// [EN] Show new ball. / [RU] Показать новый мяч.
						ball->SetVisible( true );
					}
					// [EN] Done with multiball case. / [RU] Завершить случай multiball.
					break;
				// [EN] Unknown/no power-up. / [RU] Неизвестный/пустой бонус.
				default:
					// [EN] No effect. / [RU] Без эффекта.
					break;
			}

			// Play the sound
			// [EN] Existing comment "Play the sound" translated: play power-up pickup sound on dedicated channel. / [RU] Перевод комментария «Play the sound»: проиграть звук бонуса на выделенном канале.
			session->sw->PlayShaderDirectly( "arcade_powerup", S_UNIQUE_CHANNEL );

			// Remove it
			// [EN] Existing comment "Remove it" translated: remove caught power-up from active list (stock loop skip quirk). / [RU] Перевод комментария «Remove it»: убрать пойманный бонус из активного списка (особенность пропуска в цикле).
			powerUps.RemoveIndex( i );
			// [EN] Mark caught sprite for deletion by UpdateGame. / [RU] Пометить пойманный спрайт на удаление в UpdateGame.
			pUp->removed = true;
		}
	}
}

/*
=============================
idGameBustOutWindow::UpdatePaddle
=============================
*/
/*
================
[EN] idGameBustOutWindow::UpdatePaddle: moves player paddle to follow
     horizontal cursor coordinate from gui. While bigPaddleTime > gui->GetTime()
     (active BIGPADDLE), paddle is 160 wide (x=cursor.x-80, width=160, sprite
     width=160, material doublepaddle); otherwise normal 96 wide (x=cursor.x-48,
     width=96, sprite width=96, material paddle). Updates sprite position.x and
     computes paddleVelocity = new x - old x for ball spin/paddle English.
     Called each frame while gamerunning; changes mini-game control/feel.
[RU] idGameBustOutWindow::UpdatePaddle: двигает платформу за курсором по X из
     gui. Пока bigPaddleTime > gui->GetTime() (активен BIGPADDLE), платформа
     шириной 160 (x=cursor.x-80, width=160, спрайт 160, материал doublepaddle);
     иначе обычная 96 (x=cursor.x-48, width=96, спрайт 96, материал paddle).
     Обновляет position.x спрайта и считает paddleVelocity = новый x - старый x
     для подкрутки мяча. Вызывается каждый кадр при gamerunning; влияет на
     управление мини-игрой.
================
*/
void idGameBustOutWindow::UpdatePaddle( void ) {
	// [EN] Local vector: cursor coordinates in GUI space. / [RU] Локальный вектор: координаты курсора в GUI.
	idVec2 cursorPos;
	// [EN] Local float: previous paddle X to compute velocity. / [RU] Локальный float: прошлый X платформы для скорости.
	float  oldPos = paddle->x;

	// [EN] Read cursor X from GUI. / [RU] Прочитать X курсора из GUI.
	cursorPos.x = gui->CursorX();
	// [EN] Read cursor Y from GUI (unused for horizontal paddle). / [RU] Прочитать Y курсора (не используется для горизонтальной платформы).
	cursorPos.y = gui->CursorY();

	// [EN] Big paddle bonus currently active? / [RU] Бонус большой платформы активен?
	if ( bigPaddleTime > gui->GetTime() ) {
		// [EN] Center 160-wide paddle under cursor (x-80). / [RU] Центрировать 160-ширинную платформу под курсором (x-80).
		paddle->x = cursorPos.x - 80.f;
		// [EN] Set collision rectangle width 160. / [RU] Задать ширину прямоугольника столкновений 160.
		paddle->width = 160;
		// [EN] Set sprite width 160. / [RU] Задать ширину спрайта 160.
		paddle->ent->width = 160;
		// [EN] Use double-wide paddle material. / [RU] Использовать материал широкой платформы.
		paddle->ent->SetMaterial( "game/bustout/doublepaddle" );
	// [EN] Normal paddle mode. / [RU] Обычный режим платформы.
	} else {
		// [EN] Center 96-wide paddle under cursor (x-48). / [RU] Центрировать 96-ширинную платформу под курсором (x-48).
		paddle->x = cursorPos.x - 48.f;
		// [EN] Set collision rectangle width 96. / [RU] Задать ширину прямоугольника столкновений 96.
		paddle->width = 96;
		// [EN] Set sprite width 96. / [RU] Задать ширину спрайта 96.
		paddle->ent->width = 96;
		// [EN] Restore normal paddle material. / [RU] Вернуть обычный материал платформы.
		paddle->ent->SetMaterial( "game/bustout/paddle" );
	}
	// [EN] Move paddle sprite to new X. / [RU] Переместить спрайт платформы на новый X.
	paddle->ent->position.x = paddle->x;

	// [EN] Paddle velocity = per-frame displacement (used to add English to ball bounce). / [RU] Скорость платформы = смещение за кадр (добавляет подкрутку при отскоке мяча).
	paddleVelocity = (paddle->x - oldPos);
}

/*
=============================
idGameBustOutWindow::UpdateBall
=============================
*/
/*
================
[EN] idGameBustOutWindow::UpdateBall: main ball physics/gameplay update for
     all active balls. Returns early if ballsInPlay==0. Locals: ballnum/i/j
     loop indices, playSoundBounce/playSoundBrick flags for this call, static
     bounceChannel 1..3 cycling for bounce sounds. For each ball:
       - below screen (position.y > 480): mark removed=true and continue;
       - top wall: if y<20 && velocity.y<0 flip y, and on first ceiling hit
         (`!ballHitCeiling`) multiply ballSpeed by 1.25 and set flag; mark
         bounce sound;
       - left/right walls (position.x > 608 moving right, or < 8 moving left):
         flip velocity.x, mark bounce;
       - paddle: test ball center (position + BALL_RADIUS) via
         paddle->checkCollision; on COLLIDE_UP while ball moves down
         (velocity.y > 0): flip y, build paddleVec from paddleVelocity*2 plus
         (ball.x - paddleCenterX)*2 (centerX uses 80 for big paddle/time active
         else 48), add to velocity, normalize and scale by ballSpeed, mark
         bounce; on COLLIDE_LEFT/RIGHT while moving down flip x and mark bounce;
       - bricks: reset collision=NONE, scan rows/board[i] bricks; first
         brick->checkCollision hit breaks it (isBroken=true, sprite
         fadeOut=true, optional CreatePowerup if powerup>NONE, numBricks--,
         gameScore+=100, updateScore=true; if last brick numBricks==0 also
         sprite removed=true immediately no fade), removes brick wrapper from
         row via board[i].Remove (does not delete wrapper: stock leak quirk),
         breaks loops; brick hit marks playSoundBrick;
       - bounce from brick collision: flip velocity.y for UP/DOWN or velocity.x
         for LEFT/RIGHT;
       - sounds: play "arcade_ballbounce" if playSoundBounce else
         "arcade_brickhit" if playSoundBrick on bounceChannel; if any played
         increment channel wrapping 4->1 (flags persist across balls in one
         call: stock quirk);
     After balls loop: removal pass over balls marks removed balls, decrements
     ballsInPlay and RemoveIndex(ballnum) without decrementing index (stock
     skip quirk). If ballsInPlay==0: if ballsRemaining==0 set gameOver and play
     "arcade_sadsound"; else decrement ballsRemaining and play
     "arcade_missedball"; then ClearPowerups and updateScore=true.
     Controls ball motion, brick destruction, score, lives, game over in the
     arcade mini-game.
[RU] idGameBustOutWindow::UpdateBall: главное обновление физики/игры мячей.
     Выходит сразу при ballsInPlay==0. Локальные: ballnum/i/j, флаги звуков
     playSoundBounce/playSoundBrick на вызов, статический bounceChannel 1..3.
     Для каждого мяча:
       - ниже экрана (position.y > 480): removed=true и continue;
       - потолок: при y<20 && velocity.y<0 инвертировать y, при первом ударе
         (`!ballHitCeiling`) умножить ballSpeed на 1.25 и поставить флаг;
         отметить звук отскока;
       - стены (position.x > 608 вправо или < 8 влево): инвертировать
         velocity.x, отметить звук;
       - платформа: проверить центр мяча (position + BALL_RADIUS) через
         paddle->checkCollision; при COLLIDE_UP и движении вниз (velocity.y > 0):
         инвертировать y, собрать paddleVec из paddleVelocity*2 плюс
         (ball.x - paddleCenterX)*2 (centerX: 80 для большой платформы, иначе
         48), добавить к скорости, нормализовать и умножить на ballSpeed,
         отметить звук; при COLLIDE_LEFT/RIGHT и движении вниз инвертировать x
         и отметить звук;
       - кирпичи: сбросить collision=NONE, пройти ряды/кирпичи board[i]; первое
         попадание brick->checkCollision ломает кирпич (isBroken=true, спрайт
         fadeOut=true, при powerup>NONE CreatePowerup, numBricks--,
         gameScore+=100, updateScore=true; если numBricks==0 — спрайт сразу
         removed=true без затухания), убрать обёртку кирпича из ряда через
         board[i].Remove (не удаляя объект: утечка BOBrick в оригинале), выйти
         из циклов; попадание в кирпич ставит playSoundBrick;
       - отскок от кирпича: инвертировать velocity.y для UP/DOWN или velocity.x
         для LEFT/RIGHT;
       - звуки: "arcade_ballbounce" если playSoundBounce иначе
         "arcade_brickhit" если playSoundBrick на bounceChannel; при любом звуке
         увеличить канал с 4->1 (флаги не сбрасываются между мячами за вызов:
         особенность оригинала);
     После цикла мячей: проход удаления помеченных removed, ballsInPlay-- и
     RemoveIndex(ballnum) без уменьшения индекса (пропуск следующего элемента).
     Если ballsInPlay==0: при ballsRemaining==0 gameOver=true и звук
     "arcade_sadsound"; иначе ballsRemaining-- и "arcade_missedball"; затем
     ClearPowerups и updateScore=true. Управляет движением мячей, разрушением
     кирпичей, счётом, жизнями и game over в мини-игре.
================
*/
void idGameBustOutWindow::UpdateBall( void ) {
	// [EN] Local ints: ball loop, row and brick loop indices. / [RU] Локальные int: цикл мячей, рядов и кирпичей.
	int ballnum,i,j;
	// [EN] Local bool: ball bounced this call (plays bounce sound). / [RU] Локальный bool: был отскок мяча (звук bounce).
	bool playSoundBounce = false;
	// [EN] Local bool: brick was hit this call (plays brick sound). / [RU] Локальный bool: был удар по кирпичу (звук brick).
	bool playSoundBrick = false;
	// [EN] Static int: cycled bounce sound channel 1..3 across calls. / [RU] Статический int: циклический канал звука отскока 1..3 между вызовами.
	static int bounceChannel = 1;

	// [EN] No active balls? / [RU] Нет активных мячей?
	if ( ballsInPlay == 0 ) {
		// [EN] Skip ball update. / [RU] Пропустить обновление мячей.
		return;
	}

	// [EN] Loop over active balls in balls list. / [RU] Цикл по активным мячам списка balls.
	for ( ballnum = 0; ballnum < balls.Num(); ballnum++ ) {
		// [EN] Local pointer: current ball sprite. / [RU] Локальный указатель: текущий спрайт мяча.
		BOEntity *ball = balls[ballnum];

		// Check for ball going below screen, lost ball
		// [EN] Existing comment "Check for ball going below screen, lost ball" translated: y > 480 marks ball lost for removal. / [RU] Перевод комментария «Check for ball going below screen, lost ball»: y > 480 — мяч потерян, пометить на удаление.
		if ( ball->position.y > 480.f ) {
			// [EN] Mark ball sprite removed (cleanup later). / [RU] Пометить спрайт мяча на удаление.
			ball->removed = true;
			// [EN] Do not bounce/check lost ball further. / [RU] Не обрабатывать потерянный мяч.
			continue;
		}

		// Check world collision
		// [EN] Existing comment "Check world collision" translated: top wall hit when y<20 while moving up (velocity.y<0). / [RU] Перевод комментария «Check world collision»: удар о потолок при y<20 и движении вверх (velocity.y<0).
		if ( ball->position.y < 20 && ball->velocity.y < 0 ) {
			// [EN] Reflect vertical velocity downward. / [RU] Отразить вертикальную скорость вниз.
			ball->velocity.y = -ball->velocity.y;

			// Increase ball speed when it hits ceiling
			// [EN] Existing comment "Increase ball speed when it hits ceiling" translated: only first ceiling hit until flag cleared. / [RU] Перевод комментария «Increase ball speed when it hits ceiling»: только первый удар о потолок до сброса флага.
			if ( !ballHitCeiling ) {
				// [EN] Speed up ball by 25%. / [RU] Ускорить мяч на 25%.
				ballSpeed *= 1.25f;
				// [EN] Remember ceiling speed-up was applied. / [RU] Запомнить, что ускорение от потолка применено.
				ballHitCeiling = true;
			}
			// [EN] Mark bounce sound for this call. / [RU] Отметить звук отскока на этот вызов.
			playSoundBounce = true;
		}

		// [EN] Right wall hit (x > 608 moving right)? / [RU] Удар о правую стену (x > 608 вправо)?
		if ( ball->position.x > 608 && ball->velocity.x > 0 ) {
			// [EN] Reflect horizontal velocity left. / [RU] Отразить горизонтальную скорость влево.
			ball->velocity.x = -ball->velocity.x;
			// [EN] Mark bounce sound. / [RU] Отметить звук отскока.
			playSoundBounce = true;
		// [EN] Left wall hit (x < 8 moving left)? / [RU] Удар о левую стену (x < 8 влево)?
		} else if ( ball->position.x < 8 && ball->velocity.x < 0 ) {
			// [EN] Reflect horizontal velocity right. / [RU] Отразить горизонтальную скорость вправо.
			ball->velocity.x = -ball->velocity.x;
			// [EN] Mark bounce sound. / [RU] Отметить звук отскока.
			playSoundBounce = true;
		}

		// Check for Paddle collision
		// [EN] Existing comment "Check for Paddle collision" translated: ball center = top-left position + radius offset (12,12). / [RU] Перевод комментария «Check for Paddle collision»: центр мяча = позиция + смещение радиуса (12,12).
		idVec2 ballCenter = ball->position + idVec2( BALL_RADIUS, BALL_RADIUS );
		// [EN] Test ball center against paddle brick sides. / [RU] Проверить центр мяча относительно сторон платформы.
		collideDir_t collision = paddle->checkCollision( ballCenter, ball->velocity );

		// [EN] Ball hit paddle top (COLLIDE_UP)? / [RU] Мяч попал в верх платформы (COLLIDE_UP)?
		if ( collision == COLLIDE_UP ) {
			// [EN] Ball actually moving down toward paddle? / [RU] Мяч действительно летит вниз к платформе?
			if ( ball->velocity.y > 0 ) {
				// [EN] Local vector: paddle influence/English from paddle horizontal velocity and hit offset. / [RU] Локальный вектор: влияние платформы от её скорости и смещения удара.
				idVec2	paddleVec( paddleVelocity*2, 0 );
				// [EN] Local float: paddle center X. / [RU] Локальный float: центр платформы по X.
				float	centerX;

				// [EN] Big paddle currently active? / [RU] Большая платформа сейчас активна?
				if ( bigPaddleTime > gui->GetTime() ) {
					// [EN] Big paddle center = x + 80. / [RU] Центр большой платформы = x + 80.
					centerX = paddle->x + 80.f;
				// [EN] Normal paddle. / [RU] Обычная платформа.
				} else {
					// [EN] Normal paddle center = x + 48. / [RU] Центр обычной платформы = x + 48.
					centerX = paddle->x + 48.f;
				}

				// [EN] Reflect ball upward. / [RU] Отразить мяч вверх.
				ball->velocity.y = -ball->velocity.y;

				// [EN] Add hit-position offset *2 to paddle velocity influence. / [RU] Добавить смещение удара *2 к влиянию скорости платформы.
				paddleVec.x += (ball->position.x - centerX) * 2;

				// [EN] Add paddle influence to ball velocity. / [RU] Добавить влияние платформы к скорости мяча.
				ball->velocity += paddleVec;
				// [EN] Normalize resulting velocity direction. / [RU] Нормализовать направление скорости.
				ball->velocity.NormalizeFast();
				// [EN] Scale to current ballSpeed. / [RU] Масштабировать до текущей ballSpeed.
				ball->velocity *= ballSpeed;

				// [EN] Mark bounce sound. / [RU] Отметить звук отскока.
				playSoundBounce = true;
			}
		// [EN] Ball hit paddle left/right side (note right side reported LEFT by collision quirk)? / [RU] Мяч попал в бок платформы (правая сторона из-за особенности возвращает LEFT)?
		} else if ( collision == COLLIDE_LEFT || collision == COLLIDE_RIGHT ) {
			// [EN] Only bounce sideways if ball moving down toward paddle? / [RU] Отражать вбок только при движении вниз к платформе?
			if ( ball->velocity.y > 0 ) {
				// [EN] Reflect horizontal velocity. / [RU] Отразить горизонтальную скорость.
				ball->velocity.x = -ball->velocity.x;
				// [EN] Mark bounce sound. / [RU] Отметить звук отскока.
				playSoundBounce = true;
			}
		}

		// [EN] Clear collision before brick checks. / [RU] Сбросить collision перед проверкой кирпичей.
		collision = COLLIDE_NONE;

		// Check for collision with bricks
		// [EN] Existing comment "Check for collision with bricks" translated: loop over 12 board rows. / [RU] Перевод комментария «Check for collision with bricks»: цикл по 12 рядам доски.
		for ( i=0; i<BOARD_ROWS; i++ ) {
			// [EN] Local int: brick count in current row. / [RU] Локальный int: число кирпичей в ряду.
			int num = board[i].Num();

			// [EN] Loop over bricks in row. / [RU] Цикл по кирпичам ряда.
			for ( j=0; j<num; j++ ) {
				// [EN] Local pointer: brick j in row i. / [RU] Локальный указатель: кирпич j ряда i.
				BOBrick *brick = (board[i])[j];

				// [EN] Test ball center/velocity against brick sides. / [RU] Проверить центр/скорость мяча относительно сторон кирпича.
				collision = brick->checkCollision( ballCenter, ball->velocity );
				// [EN] Any side hit? / [RU] Есть попадание в сторону?
				if ( collision ) {
					// Now break the brick if there was a collision
					// [EN] Existing comment "Now break the brick if there was a collision" translated: mark brick broken and start sprite fade-out. / [RU] Перевод комментария «Now break the brick if there was a collision»: пометить кирпич разбитым и запустить затухание спрайта.
					brick->isBroken = true;
					// [EN] Fade brick sprite out over time. / [RU] Запустить затухание спрайта кирпича.
					brick->ent->fadeOut = true;

					// [EN] Brick carries a power-up? / [RU] Кирпич несёт бонус?
					if ( brick->powerup > POWERUP_NONE ) {
						// [EN] Spawn falling power-up at brick position (local variable unused after). / [RU] Создать падающий бонус в позиции кирпича (переменная далее не используется).
						BOEntity *pUp = CreatePowerup( brick );
					}

					// [EN] One fewer intact brick remains. / [RU] На один целый кирпич меньше.
					numBricks--;
					// [EN] Award 100 points per broken brick. / [RU] Начислить 100 очков за кирпич.
					gameScore += 100;
					// [EN] Request score/status update later in frame. / [RU] Запросить обновление счёта/статуса в кадре.
					updateScore = true;

					// Go ahead an forcibly remove the last brick, no fade
					// [EN] Existing comment "Go ahead an forcibly remove the last brick, no fade" translated: last brick disappears immediately. / [RU] Перевод комментария «Go ahead an forcibly remove the last brick, no fade»: последний кирпич исчезает сразу без затухания.
					if ( numBricks == 0 ) {
						// [EN] Mark last brick sprite removed immediately. / [RU] Пометить спрайт последнего кирпича на немедленное удаление.
						brick->ent->removed = true;
					}
					// [EN] Remove brick pointer from row list without deleting wrapper (stock BOBrick leak quirk). / [RU] Убрать указатель кирпича из ряда без удаления обёртки (утечка BOBrick в оригинале).
					board[i].Remove( brick );
					// [EN] Stop scanning bricks in this row after one hit per ball. / [RU] Прекратить перебор кирпичей ряда после одного попадания мяча.
					break;
				}
			}

			// [EN] Did ball hit a brick in this row? / [RU] Мяч попал в кирпич этого ряда?
			if ( collision ) {
				// [EN] Mark brick hit sound for this call. / [RU] Отметить звук удара по кирпичу.
				playSoundBrick = true;
				// [EN] Stop checking remaining rows. / [RU] Прекратить проверку остальных рядов.
				break;
			}
		}

		// [EN] Vertical brick hit (top/bottom)? / [RU] Вертикальное попадание в кирпич (верх/низ)?
		if ( collision == COLLIDE_DOWN || collision == COLLIDE_UP ) {
			// [EN] Reflect vertical velocity. / [RU] Отразить вертикальную скорость.
			ball->velocity.y *= -1;
		// [EN] Horizontal brick hit (left/right)? / [RU] Горизонтальное попадание в кирпич (лево/право)?
		} else if ( collision == COLLIDE_LEFT || collision == COLLIDE_RIGHT ) {
			// [EN] Reflect horizontal velocity. / [RU] Отразить горизонтальную скорость.
			ball->velocity.x *= -1;
		}

		// [EN] Ball bounce sound has priority? / [RU] Звук отскока мяча приоритетнее?
		if ( playSoundBounce ) {
			// [EN] Play ball bounce sound on cycled channel. / [RU] Проиграть звук отскока мяча на циклическом канале.
			session->sw->PlayShaderDirectly( "arcade_ballbounce", bounceChannel );
		// [EN] Else brick hit sound if requested. / [RU] Иначе звук кирпича, если нужен.
		} else if ( playSoundBrick ) {
			// [EN] Play brick hit sound on cycled channel. / [RU] Проиграть звук кирпича на циклическом канале.
			session->sw->PlayShaderDirectly( "arcade_brickhit", bounceChannel );
		}

		// [EN] Any bounce/brick sound played this iteration? / [RU] Был звук отскока/кирпича в этой итерации?
		if ( playSoundBounce || playSoundBrick ) {
			// [EN] Advance to next sound channel. / [RU] Перейти к следующему звуковому каналу.
			bounceChannel++;
			// [EN] Past channel 3? / [RU] Вышли за канал 3?
			if ( bounceChannel == 4 ) {
				// [EN] Wrap back to channel 1. / [RU] Вернуться к каналу 1.
				bounceChannel = 1;
			}
		}
	}

	// Check to see if any balls were removed from play
	// [EN] Existing comment "Check to see if any balls were removed from play" translated: removal pass over balls list. / [RU] Перевод комментария «Check to see if any balls were removed from play»: проход удаления помеченных мячей.
	for ( ballnum=0; ballnum<balls.Num(); ballnum++ ) {
		// [EN] Ball sprite marked removed? / [RU] Спрайт мяча помечен removed?
		if ( balls[ballnum]->removed ) {
			// [EN] Decrement active ball count. / [RU] Уменьшить счётчик активных мячей.
			ballsInPlay--;
			// [EN] Remove ball from list (stock quirk: no ballnum--, so next element may be skipped). / [RU] Удалить мяч из списка (особенность: без ballnum--, следующий элемент может быть пропущен).
			balls.RemoveIndex( ballnum );
		}
	}

	// If all the balls were removed, update the game accordingly
	// [EN] Existing comment "If all the balls were removed, update the game accordingly" translated: no balls left in play. / [RU] Перевод комментария «If all the balls were removed, update the game accordingly»: в игре не осталось мячей.
	if ( ballsInPlay == 0 ) {
		// [EN] No spare balls/lives left? / [RU] Запасные мячи/жизни кончились?
		if ( ballsRemaining == 0 ) {
			// [EN] Enter game over state. / [RU] Войти в состояние game over.
			gameOver = true;

			// Game Over sound
			// [EN] Existing comment "Game Over sound" translated: play sad game-over sound on unique channel. / [RU] Перевод комментария «Game Over sound»: проиграть грустный звук game over на выделенном канале.
			session->sw->PlayShaderDirectly( "arcade_sadsound", S_UNIQUE_CHANNEL );
		// [EN] Lives still available after losing ball. / [RU] Жизни ещё есть после потери мяча.
		} else {
			// [EN] Consume one spare ball/life. / [RU] Потратить один запасной мяч/жизнь.
			ballsRemaining--;

			// Ball was lost, but game is not over
			// [EN] Existing comment "Ball was lost, but game is not over" translated: play missed-ball sound on unique channel. / [RU] Перевод комментария «Ball was lost, but game is not over»: проиграть звук потерянного мяча на выделенном канале.
			session->sw->PlayShaderDirectly( "arcade_missedball", S_UNIQUE_CHANNEL );
		}

		// [EN] Remove active power-ups when no balls remain. / [RU] Убрать активные бонусы, когда мячей не осталось.
		ClearPowerups();
		// [EN] Request score/GUI update. / [RU] Запросить обновление счёта/GUI.
		updateScore = true;
	}
}

/*
=============================
idGameBustOutWindow::UpdateGame
=============================
*/
/*
================
[EN] idGameBustOutWindow::UpdateGame: per-frame simulation loop called by
     Draw. Processes flags first:
       - onNewGame: ResetGameState() (resets flags/score/lives/etc),
         SetCurrentBoard() builds bricks from cached level image, sets
         gamerunning=true;
       - onContinue: clears gameOver, restores ballsRemaining=3, clears
         onContinue;
       - onNewLevel: currentLevel++, ClearBoard(), SetCurrentBoard() for new
         level, sets ballSpeed = BALL_SPEED * (1 + currentLevel/5), clamps to
         BALL_MAXSPEED, updateScore=true, clears onNewLevel. Note numBricks is
         not explicitly zeroed here (normally 0 after levelComplete; stock
         quirk if triggered early).
     If gamerunning is true: UpdatePaddle(), UpdateBall(), UpdatePowerups();
     updates every BOEntity in entities with timeSlice and current GUI time;
     then deletes sprites flagged removed (delete ent, RemoveIndex from end);
     if updateScore is set calls UpdateScore() and clears flag. Drives the
     entire arcade mini-game state each frame.
[RU] idGameBustOutWindow::UpdateGame: покадровый цикл симуляции из Draw.
     Сначала обрабатывает флаги:
       - onNewGame: ResetGameState() (сброс флагов/счёта/жизней и т.д.),
         SetCurrentBoard() строит кирпичи из кэша уровня, gamerunning=true;
       - onContinue: сброс gameOver, ballsRemaining=3, сброс onContinue;
       - onNewLevel: currentLevel++, ClearBoard(), SetCurrentBoard() для нового
         уровня, ballSpeed = BALL_SPEED * (1 + currentLevel/5), ограничение
         BALL_MAXSPEED, updateScore=true, сброс onNewLevel. Примечание:
         numBricks здесь явно не обнуляется (обычно 0 после levelComplete;
         особенность при раннем вызове).
     Если gamerunning: UpdatePaddle(), UpdateBall(), UpdatePowerups(); обновляет
     все BOEntity в entities с timeSlice и временем GUI; удаляет спрайты с
     removed=true (delete ent, RemoveIndex с конца); при updateScore вызывает
     UpdateScore() и сбрасывает флаг. Управляет всей мини-игрой каждый кадр.
================
*/
void idGameBustOutWindow::UpdateGame() {
	// [EN] Local int loop index. / [RU] Локальный int-индекс цикла.
	int i;

	// [EN] New Game flag set by GUI? / [RU] Флаг новой игры от GUI?
	if ( onNewGame ) {
		// [EN] Reset all game flags/score/lives/paddle fields (also clears onNewGame). / [RU] Сбросить флаги/счёт/жизни/поля платформы (и onNewGame).
		ResetGameState();

		// Create Board
		// [EN] Existing comment "Create Board" translated: build bricks for level 1 from cached board image. / [RU] Перевод комментария «Create Board»: построить кирпичи уровня 1 из кэша картинки.
		SetCurrentBoard();

		// [EN] Start game loop. / [RU] Запустить игровой цикл.
		gamerunning = true;
	}
	// [EN] Continue flag set after Game Over? / [RU] Флаг продолжения после Game Over?
	if ( onContinue ) {
		// [EN] Clear game over state. / [RU] Снять состояние game over.
		gameOver = false;
		// [EN] Restore three spare balls/lives. / [RU] Вернуть три запасных мяча/жизни.
		ballsRemaining = 3;

		// [EN] Consume continue flag. / [RU] Сбросить флаг onContinue.
		onContinue = false;
	}
	// [EN] New level requested? / [RU] Запрошен новый уровень?
	if ( onNewLevel ) {
		// [EN] Advance level counter. / [RU] Увеличить номер уровня.
		currentLevel++;

		// [EN] Remove current board bricks/power-ups. / [RU] Убрать кирпичи/бонусы текущей доски.
		ClearBoard();
		// [EN] Build bricks for new level image (modulo numLevels). / [RU] Построить кирпичи нового уровня (по модулю numLevels).
		SetCurrentBoard();

		// [EN] Scale ball speed with level: BALL_SPEED * (1 + currentLevel/5). / [RU] Масштабировать скорость мяча уровнем: BALL_SPEED * (1 + currentLevel/5).
		ballSpeed = BALL_SPEED * ( 1.f + ((float)currentLevel/5.f) );
		// [EN] Speed above cap? / [RU] Скорость выше предела?
		if ( ballSpeed > BALL_MAXSPEED ) {
			// [EN] Clamp ball speed to BALL_MAXSPEED. / [RU] Ограничить скорость значением BALL_MAXSPEED.
			ballSpeed = BALL_MAXSPEED;
		}
		// [EN] Request score/GUI refresh for new level. / [RU] Запросить обновление счёта/GUI для нового уровня.
		updateScore = true;
		// [EN] Consume new-level flag. / [RU] Сбросить флаг onNewLevel.
		onNewLevel = false;
	}

	// [EN] Simulate only while game is running. / [RU] Симулировать только пока игра идёт.
	if(gamerunning == true) {

		// [EN] Move paddle to cursor and update its width/material. / [RU] Двигать платформу за курсором и обновить ширину/материал.
		UpdatePaddle();
		// [EN] Advance balls, collisions, bricks, score/lives. / [RU] Продвинуть мячи, столкновения, кирпичи, счёт/жизни.
		UpdateBall();
		// [EN] Move/collect falling power-ups. / [RU] Двигать/ловить падающие бонусы.
		UpdatePowerups();

		// [EN] Update all sprite motion/fading for this frame. / [RU] Обновить движение/затухание всех спрайтов за кадр.
		for( i = 0; i < entities.Num(); i++ ) {
			// [EN] Integrate sprite i by fixed timeSlice and current GUI time. / [RU] Продвинуть спрайт i на фиксированный timeSlice и время GUI.
			entities[i]->Update( timeSlice, gui->GetTime() );
		}

		// Delete entities that need to be deleted
		// [EN] Existing comment "Delete entities that need to be deleted" translated: clean up removed sprites from end of list. / [RU] Перевод комментария «Delete entities that need to be deleted»: удалить помеченные спрайты с конца списка.
		for( i = entities.Num()-1; i >= 0; i-- ) {
			// [EN] Sprite marked for removal? / [RU] Спрайт помечен на удаление?
			if( entities[i]->removed ) {
				// [EN] Local pointer: sprite being deleted. / [RU] Локальный указатель: удаляемый спрайт.
				BOEntity* ent = entities[i];
				// [EN] Delete sprite object. / [RU] Удалить объект спрайта.
				delete ent;
				// [EN] Remove pointer from entities list. / [RU] Убрать указатель из списка entities.
				entities.RemoveIndex(i);
			}
		}

		// [EN] Score/status update pending? / [RU] Есть отложенное обновление счёта/статуса?
		if ( updateScore ) {
			// [EN] Run score/level/extra-ball/GUI update. / [RU] Выполнить обновление счёта/уровня/доп. мяча/GUI.
			UpdateScore();
			// [EN] Clear pending score update flag. / [RU] Сбросить флаг updateScore.
			updateScore = false;
		}
	}
}
