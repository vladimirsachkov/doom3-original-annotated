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
[EN] File overview (Game_network.cpp): network synchronization layer of the
     game module. In multiplayer it packs world state into snapshots, sends
     reliable messages (decl remaps, spawn/delete entities, chat, sounds,
     votes, portal states), restores them on the client, predicts local
     movement, serves HTTP pak redirects and manages the network event queue.
     A mistake here causes desyncs, missing/duplicated entities, wrong
     multiplayer sounds, chat/vote breakage or disconnects, not single-player
     rendering (except debug lagometer/snapshot overlays).
[RU] Обзор файла (Game_network.cpp): сетевой слой синхронизации игрового
     модуля. В мультиплеере упаковывает состояние мира в снапшоты, шлёт
     надёжные сообщения (переназначение деклараций, спавн/удаление сущностей,
     чат, звуки, голосования, состояния порталов), восстанавливает их на
     клиенте, предсказывает локальное движение, отдаёт HTTP-редиректы для pak
     и обслуживает очередь сетевых событий. Ошибка здесь вызывает рассинхрон,
     пропажу/дубли сущностей, неверные звуки, поломку чата/голосований или
     разрыв соединения, а не отрисовку одиночной игры (кроме отладочных
     оверлеев лагометра/снапшотов).
=============================================================================
*/
#include "../idlib/precompiled.h"
// [EN] MSVC precompiled-header stop marker. / [RU] Маркер остановки предкомпилированного заголовка MSVC.
#pragma hdrstop

// [EN] Main game header: idGameLocal, entity/snapshot/message types and game globals. / [RU] Главный заголовок игры: idGameLocal, типы сущностей/снапшотов/сообщений и глобалы игры.
#include "Game_local.h"

/*
=============================================================================
[EN] Existing overview translated: this file is largely client-side game code.
     Entity events do not work there and should not be issued; entities should
     never be spawned outside idGameLocal::ClientReadSnapshot. In practice the
     client creates entities only while applying a received snapshot so that
     server and client stay in sync; violating this causes duplicate/missing
     objects and unreliable prediction.
[RU] Перевод существующего обзора: этот файл в основном клиентский игровой
     код. События сущностей там не работают и не должны выдаваться; сущности
     нельзя спавнить вне idGameLocal::ClientReadSnapshot. На практике клиент
     создаёт сущности только при применении полученного снапшота, чтобы
     сервер и клиент оставались синхронными; нарушение даёт дубли/пропажу
     объектов и ненадёжное предсказание.
=============================================================================
*/
/*
===============================================================================

	Client running game code:
	- entity events don't work and should not be issued
	- entities should never be spawned outside idGameLocal::ClientReadSnapshot

===============================================================================
*/

// [EN] Existing comments above translated: ASYNC_WRITE_TAGS adds tags to the network protocol for internal consistency checks and changes the protocol. / [RU] Перевод комментариев выше: ASYNC_WRITE_TAGS добавляет метки в сетевой протокол для внутренней проверки согласованности и меняет сам протокол.
// adds tags to the network protocol to detect when things go bad ( internal consistency )
// NOTE: this changes the network protocol
// [EN] If ASYNC_WRITE_TAGS is not predefined by the build, define it here (disabled by default: 0). / [RU] Если ASYNC_WRITE_TAGS не задан сборкой, определить здесь (по умолчанию отключено: 0).
#ifndef ASYNC_WRITE_TAGS
	// [EN] Default ASYNC_WRITE_TAGS = 0: snapshot tag words are not written/read, protocol stays compact. / [RU] По умолчанию ASYNC_WRITE_TAGS = 0: слова-метки снапшотов не пишутся/читаются, протокол компактнее.
	#define ASYNC_WRITE_TAGS 0
// [EN] End of ASYNC_WRITE_TAGS default guard. / [RU] Конец защиты значения по умолчанию ASYNC_WRITE_TAGS.
#endif

// [EN] Cvar net_clientShowSnapshot: debug visualization mode of received snapshots (0 off, 1 only changed, 2 only with baseline, 3 all nearby). / [RU] Cvar net_clientShowSnapshot: режим отладочной визуализации полученных снапшотов (0 выкл, 1 только изменённые, 2 только с базой, 3 все рядом).
idCVar net_clientShowSnapshot( "net_clientShowSnapshot", "0", CVAR_GAME | CVAR_INTEGER, "", 0, 3, idCmdSystem::ArgCompletion_Integer<0,3> );
// [EN] Cvar net_clientShowSnapshotRadius: radius around the player for snapshot debug bounds/text. / [RU] Cvar net_clientShowSnapshotRadius: радиус вокруг игрока для отладочных рамок/текста снапшотов.
idCVar net_clientShowSnapshotRadius( "net_clientShowSnapshotRadius", "128", CVAR_GAME | CVAR_FLOAT, "" );
// [EN] Cvar net_clientSmoothing: smoothing factor for other clients' positions/angles (0..0.95), reduces remote jitter. / [RU] Cvar net_clientSmoothing: коэффициент сглаживания позиций/углов других клиентов (0..0.95), уменьшает дрожание.
idCVar net_clientSmoothing( "net_clientSmoothing", "0.8", CVAR_GAME | CVAR_FLOAT, "smooth other clients angles and position.", 0.0f, 0.95f );
// [EN] Cvar net_clientSelfSmoothing: self-position smoothing when network prediction error exceeds threshold. / [RU] Cvar net_clientSelfSmoothing: сглаживание собственной позиции при сетевой ошибке предсказания.
idCVar net_clientSelfSmoothing( "net_clientSelfSmoothing", "0.6", CVAR_GAME | CVAR_FLOAT, "smooth self position if network causes prediction error.", 0.0f, 0.95f );
// [EN] Cvar net_clientMaxPrediction: maximum milliseconds the client may predict ahead of the server (NOCHEAT). / [RU] Cvar net_clientMaxPrediction: максимум миллисекунд предсказания клиента вперёд сервера (NOCHEAT).
idCVar net_clientMaxPrediction( "net_clientMaxPrediction", "1000", CVAR_SYSTEM | CVAR_INTEGER | CVAR_NOCHEAT, "maximum number of milliseconds a client can predict ahead of server." );
// [EN] Cvar net_clientLagOMeter: toggles drawing the prediction/lag graph in multiplayer (archived). / [RU] Cvar net_clientLagOMeter: включает график предсказания/задержки в мультиплеере (сохраняется).
idCVar net_clientLagOMeter( "net_clientLagOMeter", "1", CVAR_GAME | CVAR_BOOL | CVAR_NOCHEAT | CVAR_ARCHIVE, "draw prediction graph" );

/*
================
idGameLocal::InitAsyncNetwork
================
*/
/*
================
[EN] idGameLocal::InitAsyncNetwork: resets all network synchronization state
     when a map starts. Clears per-client declaration remap tables, zeroes
     client entity baseline states, per-client PVS bit arrays and snapshot
     lists, initializes normal/saved event queues, computes entityDefBits
     (negative bit count for delta encoding of entityDef index), resets local
     client number/time/frame flag and reads smoothing cvar. Affects how every
     later snapshot and reliable message is encoded/decoded.
[RU] idGameLocal::InitAsyncNetwork: сбрасывает сетевое состояние при старте
     карты. Очищает таблицы переназначения деклараций для клиентов, обнуляет
     базовые состояния сущностей, PVS-битовые массивы и списки снапшотов,
     инициализирует обычную и сохранённую очереди событий, вычисляет
     entityDefBits (отрицательное число бит для дельта-кодирования индекса
     entityDef), сбрасывает локальный номер/время/флаг кадра клиента и читает
     cvar сглаживания. Влияет на кодирование/декодирование всех снапшотов и
     надёжных сообщений.
================
*/
void idGameLocal::InitAsyncNetwork( void ) {
	// [EN] Local ints: client loop index and declaration type loop index. / [RU] Локальные int: индекс клиента и индекс типа декларации.
	int i, type;

	// [EN] Loop over all client slots. / [RU] Цикл по всем слотам клиентов.
	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		// [EN] Loop over every declaration type known to declManager. / [RU] Цикл по всем типам деклараций из declManager.
		for ( type = 0; type < declManager->GetNumDeclTypes(); type++ ) {
			// [EN] Clear client decl remap list for this type. / [RU] Очистить список переназначения деклараций клиента для этого типа.
			clientDeclRemap[i][type].Clear();
		}
	}

	// [EN] Zero all saved entity baseline states for all clients. / [RU] Обнулить все сохранённые базовые состояния сущностей всех клиентов.
	memset( clientEntityStates, 0, sizeof( clientEntityStates ) );
	// [EN] Zero per-client PVS visibility bit arrays. / [RU] Обнулить PVS-массивы видимости клиентов.
	memset( clientPVS, 0, sizeof( clientPVS ) );
	// [EN] Zero per-client snapshot linked-list heads. / [RU] Обнулить головы списков снапшотов клиентов.
	memset( clientSnapshots, 0, sizeof( clientSnapshots ) );

	// [EN] Initialize network event queue allocator/list. / [RU] Инициализировать очередь сетевых событий.
	eventQueue.Init();
	// [EN] Initialize saved-event queue for late-joining clients. / [RU] Инициализировать очередь сохранённых событий для поздно подключившихся.
	savedEventQueue.Init();

	// [EN] Negative bit count needed to delta-encode entityDef indices (BitsForInteger + sign bit). / [RU] Отрицательное число бит для дельта-кодирования индекса entityDef (BitsForInteger + знаковый бит).
	entityDefBits = -( idMath::BitsForInteger( declManager->GetNumDecls( DECL_ENTITYDEF ) ) + 1 );
	// [EN] Local client slot starts at 0; on a listen server SetLocalUser overwrites it with the real local player slot. / [RU] Локальный слот клиента сначала 0; на listen-сервере SetLocalUser перезапишет его реальным слотом игрока.
	localClientNum = 0; // on a listen server SetLocalUser will set this right
	// [EN] Reset real client time accumulator. / [RU] Сбросить накопленное реальное время клиента.
	realClientTime = 0;
	// [EN] Mark the next frame as new. / [RU] Отметить следующий кадр как новый.
	isNewFrame = true;
	// [EN] Cache smoothing factor from cvar. / [RU] Закешировать коэффициент сглаживания из cvar.
	clientSmoothing = net_clientSmoothing.GetFloat();
}

/*
================
idGameLocal::ShutdownAsyncNetwork
================
*/
/*
================
[EN] idGameLocal::ShutdownAsyncNetwork: frees all network state when leaving
     a map. Shuts down entity-state/snapshot/event block allocators and zeroes
     baseline states, PVS arrays and snapshot heads so stale pointers never
     survive into the next map.
[RU] idGameLocal::ShutdownAsyncNetwork: освобождает сетевое состояние при
     выходе с карты. Выключает аллокаторы состояний/снапшотов/событий и
     обнуляет базовые состояния, PVS-массивы и головы списков, чтобы старые
     указатели не пережили смену карты.
================
*/
void idGameLocal::ShutdownAsyncNetwork( void ) {
	// [EN] Destroy all entity state blocks. / [RU] Уничтожить блоки состояний сущностей.
	entityStateAllocator.Shutdown();
	// [EN] Destroy all snapshot blocks. / [RU] Уничтожить блоки снапшотов.
	snapshotAllocator.Shutdown();
	// [EN] Destroy normal event queue blocks. / [RU] Уничтожить блоки очереди событий.
	eventQueue.Shutdown();
	// [EN] Destroy saved event queue blocks. / [RU] Уничтожить блоки очереди сохранённых событий.
	savedEventQueue.Shutdown();
	// [EN] Clear baseline entity state pointers. / [RU] Очистить указатели базовых состояний.
	memset( clientEntityStates, 0, sizeof( clientEntityStates ) );
	// [EN] Clear PVS arrays. / [RU] Очистить PVS-массивы.
	memset( clientPVS, 0, sizeof( clientPVS ) );
	// [EN] Clear snapshot list heads. / [RU] Очистить головы списков снапшотов.
	memset( clientSnapshots, 0, sizeof( clientSnapshots ) );
}

/*
================
idGameLocal::InitLocalClient
================
*/
/*
================
[EN] idGameLocal::InitLocalClient: switches gameLocal into client mode for
     clientNum so prediction and snapshot code run as that local client. Sets
     isServer=false, isClient=true, localClientNum and refreshes smoothing
     cvar. Called before reading/applying snapshots and reliable messages.
[RU] idGameLocal::InitLocalClient: переключает gameLocal в клиентский режим для
     clientNum, чтобы предсказание и снапшоты работали от имени этого клиента.
     Ставит isServer=false, isClient=true, localClientNum и обновляет cvar
     сглаживания. Вызывается перед чтением/применением снапшотов и сообщений.
@param clientNum [EN] Local client slot / [RU] Слот локального клиента
================
*/
void idGameLocal::InitLocalClient( int clientNum ) {
	// [EN] This instance is not the server. / [RU] Этот экземпляр не сервер.
	isServer = false;
	// [EN] This instance is a client. / [RU] Этот экземпляр — клиент.
	isClient = true;
	// [EN] Remember which client slot is local. / [RU] Запомнить локальный слот клиента.
	localClientNum = clientNum;
	// [EN] Refresh smoothing factor from cvar. / [RU] Обновить коэффициент сглаживания из cvar.
	clientSmoothing = net_clientSmoothing.GetFloat();
}

/*
================
idGameLocal::InitClientDeclRemap
================
*/
/*
================
[EN] idGameLocal::InitClientDeclRemap: builds the initial client declaration
     remap table for a client. Only implicit DECL_MATERIAL and DECL_SOUND
     declarations need remapping (their indices differ between server/client);
     all non-implicit declarations are synchronized by the decl checksum and
     mapped to themselves. For each relevant type the table is sized to the
     local declaration count filled with -1, then all leading non-implicit
     entries are set to identity until the first implicit declaration; after
     that every remaining declaration is considered implicit and awaits
     ServerSendDeclRemapToClient/REMAP_DECL messages.
[RU] idGameLocal::InitClientDeclRemap: строит начальную таблицу переназначения
     деклараций для клиента. Переназначать нужно только неявные (implicit)
     DECL_MATERIAL и DECL_SOUND, так как их индексы у сервера и клиента
     различаются; все не-implicit декларации синхронизированы контрольной
     суммой decl manager и отображаются сами в себя. Для каждого типа таблица
     заполняется -1 по числу локальных деклараций, затем ведущие не-implicit
     записи получают тождественное отображение до первой implicit; далее все
     оставшиеся считаются implicit и ждут сообщений
     ServerSendDeclRemapToClient/REMAP_DECL.
@param clientNum [EN] Client slot whose table is built / [RU] Слот клиента, для которого строится таблица
================
*/
void idGameLocal::InitClientDeclRemap( int clientNum ) {
	// [EN] Locals: declaration type index, declaration loop index, declaration count. / [RU] Локальные: индекс типа, индекс декларации, число деклараций.
	int type, i, num;

	// [EN] Loop over all declaration types. / [RU] Цикл по всем типам деклараций.
	for ( type = 0; type < declManager->GetNumDeclTypes(); type++ ) {

		// [EN] Existing comment translated: only implicit material and sound shader declarations are remapped. / [RU] Перевод комментария: переназначаются только неявные декларации материалов и звуковых шейдеров.
		// only implicit materials and sound shaders decls are used
		// [EN] Skip all other declaration types. / [RU] Пропустить остальные типы деклараций.
		if ( type != DECL_MATERIAL && type != DECL_SOUND ) {
			// [EN] Continue to next declaration type. / [RU] Перейти к следующему типу.
			continue;
		}

		// [EN] Number of declarations of this type on the client. / [RU] Число деклараций этого типа на клиенте.
		num = declManager->GetNumDecls( (declType_t) type );
		// [EN] Clear remap list for this client/type. / [RU] Очистить список переназначения клиента/типа.
		clientDeclRemap[clientNum][type].Clear();
		// [EN] Resize list to num entries initialized with -1 (unmapped). / [RU] Задать размер num, заполнив -1 (не переназначено).
		clientDeclRemap[clientNum][type].AssureSize( num, -1 );

		// [EN] Existing comments translated: pre-initialize remap with non-implicit declarations; they are always in the same order and synchronized between server and client thanks to the declaration manager checksum. / [RU] Перевод комментариев: заранее заполнить таблицу не-implicit декларациями; они всегда идут в одном порядке и синхронны у сервера и клиента благодаря контрольной сумме decl manager.
		// pre-initialize the remap with non-implicit decls, all non-implicit decls are always going
		// to be in order and in sync between server and client because of the decl manager checksum
		// [EN] Walk declarations in manager order. / [RU] Пройти декларации в порядке менеджера.
		for ( i = 0; i < num; i++ ) {
			// [EN] Fetch declaration by index without loading it. / [RU] Получить декларацию по индексу без загрузки.
			const idDecl *decl = declManager->DeclByIndex( (declType_t) type, i, false );
			// [EN] First implicit declaration reached? / [RU] Достигнута первая неявная декларация?
			if ( decl->IsImplicit() ) {
				// [EN] Existing comment translated: once the first implicit declaration is found, all remaining declarations are considered implicit as well. / [RU] Перевод комментария: после первой implicit-декларации все оставшиеся также считаются implicit.
				// once the first implicit decl is found all remaining decls are considered implicit as well
				// [EN] Stop identity mapping; rest stays -1 until server remaps. / [RU] Прекратить тождественное отображение; остаток остаётся -1 до переназначения сервером.
				break;
			}
			// [EN] Non-implicit declaration maps to its own index. / [RU] Не-implicit декларация отображается в собственный индекс.
			clientDeclRemap[clientNum][type][i] = i;
		}
	}
}

/*
================
idGameLocal::ServerSendDeclRemapToClient
================
*/
/*
================
[EN] idGameLocal::ServerSendDeclRemapToClient: sends one reliable
     GAME_RELIABLE_MESSAGE_REMAP_DECL for a declaration type/index to a client.
     Skips empty client slots, grows the client's remap array if needed, skips
     already remapped indices, errors out on an invalid server declaration,
     marks the index as mapped and sends type byte + index long + declaration
     name string. On the client this message builds the local index mapping.
[RU] idGameLocal::ServerSendDeclRemapToClient: отправляет клиенту одно надёжное
     сообщение GAME_RELIABLE_MESSAGE_REMAP_DECL для типа/индекса декларации.
     Пропускает пустой слот клиента, расширяет таблицу при необходимости,
     пропускает уже переназначенный индекс, фатально ошибется при неверной
     декларации сервера, помечает индекс и шлёт байт типа + long индекса +
     строку имени. На клиенте это сообщение строит локальное отображение.
@param clientNum [EN] Target client slot / [RU] Целевой слот клиента
@param type [EN] Declaration type / [RU] Тип декларации
@param index [EN] Declaration index on the server / [RU] Индекс декларации на сервере
================
*/
void idGameLocal::ServerSendDeclRemapToClient( int clientNum, declType_t type, int index ) {
	// [EN] Local reliable message encoder. / [RU] Локальный кодировщик надёжного сообщения.
	idBitMsg	outMsg;
	// [EN] Local buffer for encoded message. / [RU] Локальный буфер сообщения.
	byte		msgBuf[MAX_GAME_MESSAGE_SIZE];

	// [EN] Existing comment translated: if no client is connected for this slot, do nothing. / [RU] Перевод комментария: если клиент в этом слоте не подключён, ничего не делать.
	// if no client connected for this spot
	// [EN] Check client slot has an entity/player. / [RU] Проверить наличие сущности/игрока в слоте.
	if ( entities[clientNum] == NULL ) {
		// [EN] No client - return. / [RU] Клиента нет — выйти.
		return;
	}
	// [EN] Existing comment translated: grow remap list if index is outside it. / [RU] Перевод комментария: увеличить таблицу, если индекс за её пределами.
	// increase size of list if required
	// [EN] Index beyond current table size? / [RU] Индекс за текущим размером таблицы?
	if ( index >= clientDeclRemap[clientNum][type].Num() ) {
		// [EN] Grow table to index+1 with -1 defaults. / [RU] Увеличить таблицу до index+1 со значениями -1.
		clientDeclRemap[clientNum][(int)type].AssureSize( index + 1, -1 );
	}
	// [EN] Existing comment translated: if this index was already remapped, skip. / [RU] Перевод комментария: если индекс уже переназначен, пропустить.
	// if already remapped
	// [EN] Already mapped (not -1)? / [RU] Уже отображён (не -1)?
	if ( clientDeclRemap[clientNum][(int)type][index] != -1 ) {
		// [EN] Nothing to send. / [RU] Отправлять нечего.
		return;
	}

	// [EN] Look up server declaration by type/index. / [RU] Найти декларацию сервера по типу/индексу.
	const idDecl *decl = declManager->DeclByIndex( type, index, false );
	// [EN] Invalid declaration index? / [RU] Неверный индекс декларации?
	if ( decl == NULL ) {
		// [EN] Fatal game error: bad declaration index. / [RU] Фатальная ошибка: неверный индекс декларации.
		gameLocal.Error( "server tried to remap bad %s decl index %d", declManager->GetDeclNameFromType( type ), index );
		// [EN] Unreachable return after Error. / [RU] Недостижимый return после Error.
		return;
	}

	// [EN] Existing comment translated: mark this index as mapped on the server. / [RU] Перевод комментария: отметить индекс как отображённый на сервере.
	// set the index at the server
	// [EN] Identity mapping on server side table. / [RU] Тождественное отображение в серверной таблице.
	clientDeclRemap[clientNum][(int)type][index] = index;

	// [EN] Existing comment translated: build and send the update to the client. / [RU] Перевод комментария: собрать и отправить обновление клиенту.
	// write update to client
	// [EN] Initialize message over local buffer. / [RU] Инициализировать сообщение локальным буфером.
	outMsg.Init( msgBuf, sizeof( msgBuf ) );
	// [EN] Start writing bits. / [RU] Начать запись бит.
	outMsg.BeginWriting();
	// [EN] Message type: declaration remap. / [RU] Тип сообщения: переназначение декларации.
	outMsg.WriteByte( GAME_RELIABLE_MESSAGE_REMAP_DECL );
	// [EN] Write declaration type byte. / [RU] Записать байт типа декларации.
	outMsg.WriteByte( type );
	// [EN] Write server declaration index. / [RU] Записать индекс декларации сервера.
	outMsg.WriteLong( index );
	// [EN] Write declaration name so client can find local equivalent. / [RU] Записать имя декларации для поиска локального эквивалента.
	outMsg.WriteString( decl->GetName() );
	// [EN] Send reliable message to that client only. / [RU] Отправить надёжное сообщение только этому клиенту.
	networkSystem->ServerSendReliableMessage( clientNum, outMsg );
}

/*
================
idGameLocal::ServerRemapDecl
================
*/
/*
================
[EN] idGameLocal::ServerRemapDecl: server-side entry point called when an
     implicit material/sound declaration index is about to be written to a
     snapshot. For non-material/non-sound types returns index unchanged. For
     clientNum == -1 broadcasts ServerSendDeclRemapToClient to every client
     slot (used while writing entity states for all clients); otherwise sends
     only to one client. Stock implementation always returns the same index.
[RU] idGameLocal::ServerRemapDecl: серверная точка входа при записи индекса
     implicit-декларации материала/звука в снапшот. Для прочих типов возвращает
     индекс без изменений. При clientNum == -1 рассылает
     ServerSendDeclRemapToClient всем клиентам (при записи для всех), иначе —
     одному. Оригинал всегда возвращает тот же индекс.
@param clientNum [EN] Client slot or -1 for all clients / [RU] Слот клиента или -1 для всех
@param type [EN] Declaration type / [RU] Тип декларации
@param index [EN] Server declaration index / [RU] Индекс декларации на сервере
@return [EN] Declaration index to encode / [RU] Индекс декларации для кодирования
================
*/
int idGameLocal::ServerRemapDecl( int clientNum, declType_t type, int index ) {

	// [EN] Existing comment translated: only implicit materials and sound shaders are remapped. / [RU] Перевод комментария: переназначаются только неявные материалы и звуковые шейдеры.
	// only implicit materials and sound shaders decls are used
	// [EN] Non-implicit type? / [RU] Тип не относится к implicit?
	if ( type != DECL_MATERIAL && type != DECL_SOUND ) {
		// [EN] Return original index unchanged. / [RU] Вернуть исходный индекс без изменений.
		return index;
	}

	// [EN] -1 means notify every client. / [RU] -1 означает уведомить всех клиентов.
	if ( clientNum == -1 ) {
		// [EN] Loop over all possible client slots. / [RU] Цикл по всем слотам клиентов.
		for ( int i = 0; i < MAX_CLIENTS; i++ ) {
			// [EN] Send/remap for slot i (no-op if empty/remapped). / [RU] Отправить/переназначить для слота i (пусто/уже есть — без эффекта).
			ServerSendDeclRemapToClient( i, type, index );
		}
	// [EN] Single-client request. / [RU] Запрос для одного клиента.
	} else {
		// [EN] Send/remap only for that client. / [RU] Отправить/переназначить только этому клиенту.
		ServerSendDeclRemapToClient( clientNum, type, index );
	}
	// [EN] Return index for the snapshot field. / [RU] Вернуть индекс для поля снапшота.
	return index;
}

/*
================
idGameLocal::ClientRemapDecl
================
*/
/*
================
[EN] idGameLocal::ClientRemapDecl: translates a server declaration index
     received in a snapshot/reliable message into the local client index.
     Non-implicit types pass through; negative indexes (NULL declaration)
     pass through; if the remap table was not initialized, index is beyond the
     table, or entry is still -1 (not remapped yet), raises fatal gameLocal
     Error with explanation and returns -1. Prevents rendering/playing wrong
     material or sound on clients.
[RU] idGameLocal::ClientRemapDecl: переводит индекс декларации сервера из
     снапшота/сообщения в локальный индекс клиента. Прочие типы и отрицательные
     индексы (NULL-декларация) возвращаются как есть; если таблица ещё не
     инициализирована, индекс вне таблицы или запись -1 (ещё не переназначена)
     — фатальный Error с пояснением и возврат -1. Не даёт клиенту использовать
     чужой материал или звук.
@param type [EN] Declaration type / [RU] Тип декларации
@param index [EN] Server-side declaration index / [RU] Индекс декларации сервера
@return [EN] Local declaration index or -1 on error / [RU] Локальный индекс или -1 при ошибке
================
*/
int idGameLocal::ClientRemapDecl( declType_t type, int index ) {

	// [EN] Existing comment translated: only implicit materials and sound shaders are remapped. / [RU] Перевод комментария: переназначаются только неявные материалы и звуковые шейдеры.
	// only implicit materials and sound shaders decls are used
	// [EN] Non-implicit type? / [RU] Тип не implicit?
	if ( type != DECL_MATERIAL && type != DECL_SOUND ) {
		// [EN] Use index unchanged. / [RU] Использовать индекс без изменений.
		return index;
	}

	// [EN] Existing comment translated: negative indexes are sometimes used for NULL declarations. / [RU] Перевод комментария: отрицательные индексы иногда означают NULL-декларацию.
	// negative indexes are sometimes used for NULL decls
	// [EN] Negative index? / [RU] Отрицательный индекс?
	if ( index < 0 ) {
		// [EN] Pass negative index through. / [RU] Вернуть отрицательный индекс как есть.
		return index;
	}

	// [EN] Existing comment translated: make sure the remap table is valid. / [RU] Перевод комментария: убедиться, что таблица переназначения валидна.
	// make sure the index is valid
	// [EN] Remap table empty/uninitialized? / [RU] Таблица пуста/не инициализирована?
	if ( clientDeclRemap[localClientNum][(int)type].Num() == 0 ) {
		// [EN] Fatal error: declaration arrived before remap init. / [RU] Фатальная ошибка: декларация пришла до инициализации таблицы.
		gameLocal.Error( "client received decl index %d before %s decl remap was initialized", index, declManager->GetDeclNameFromType( type ) );
		// [EN] Return -1 after Error. / [RU] Вернуть -1 после Error.
		return -1;
	}
	// [EN] Index outside remap table? / [RU] Индекс вне таблицы?
	if ( index >= clientDeclRemap[localClientNum][(int)type].Num() ) {
		// [EN] Fatal error: unmapped declaration index. / [RU] Фатальная ошибка: непереназначенный индекс.
		gameLocal.Error( "client received unmapped %s decl index %d from server", declManager->GetDeclNameFromType( type ), index );
		// [EN] Return -1 after Error. / [RU] Вернуть -1 после Error.
		return -1;
	}
	// [EN] Entry still -1 (server never sent mapping)? / [RU] Запись всё ещё -1 (сервер не прислал отображение)?
	if ( clientDeclRemap[localClientNum][(int)type][index] == -1 ) {
		// [EN] Fatal error for unmapped index. / [RU] Фатальная ошибка непереназначенного индекса.
		gameLocal.Error( "client received unmapped %s decl index %d from server", declManager->GetDeclNameFromType( type ), index );
		// [EN] Return -1 after Error. / [RU] Вернуть -1 после Error.
		return -1;
	}
	// [EN] Return translated local declaration index. / [RU] Вернуть локальный индекс декларации.
	return clientDeclRemap[localClientNum][type][index];
}

/*
================
idGameLocal::ServerAllowClient
================
*/
/*
================
[EN] idGameLocal::ServerAllowClient: connection admission policy for a new
     client. Clears reason, rejects with ALLOW_NOTYET when si_pure requires
     pure readiness, max players is zero or full; allows without password when
     si_usepass is false; if password mode is on but g_password is empty warns
     in console/chat and rejects; compares g_password with supplied password
     and returns ALLOW_YES or ALLOW_BADPASS. Directly controls who can join a
     multiplayer game and which message they see.
[RU] idGameLocal::ServerAllowClient: политика допуска нового клиента. Очищает
     reason, возвращает ALLOW_NOTYET, если si_pure требует pure-готовности,
     лимит игроков 0 или сервер полон; без пароля при si_usepass=false пускает;
     если пароль включён, но g_password пуст — предупреждает в консоли/чате и
     отказывает; сравнивает g_password с переданным паролем и возвращает
     ALLOW_YES или ALLOW_BADPASS. Непосредственно решает, кто войдёт в игру.
@param numClients [EN] Current connected client count / [RU] Текущее число клиентов
@param IP [EN] Client IP string / [RU] IP клиента
@param guid [EN] Client GUID string / [RU] GUID клиента
@param password [EN] Supplied password / [RU] Введённый пароль
@param reason [EN] Output localized reason on refusal / [RU] Выходная причина отказа
@return [EN] allowReply_t decision / [RU] Решение allowReply_t
================
*/
allowReply_t idGameLocal::ServerAllowClient( int numClients, const char *IP, const char *guid, const char *password, char reason[ MAX_STRING_CHARS ] ) {
	// [EN] Default empty reason string. / [RU] Пустая строка причины по умолчанию.
	reason[0] = '\0';

	// [EN] Pure-server check enabled and not ready? / [RU] Проверка pure включена и не готова?
	if ( serverInfo.GetInt( "si_pure" ) && !mpGame.IsPureReady() ) {
		// [EN] Localized reason: server not ready yet. / [RU] Локализованная причина: сервер ещё не готов.
		idStr::snPrintf( reason, MAX_STRING_CHARS, "#str_07139" );
		// [EN] Tell caller to retry later. / [RU] Попросить клиента повторить позже.
		return ALLOW_NOTYET;
	}

	// [EN] Max players cvar is zero? / [RU] Лимит игроков равен нулю?
	if ( !serverInfo.GetInt( "si_maxPlayers" ) ) {
		// [EN] Localized reason: server has no slots. / [RU] Локализованная причина: нет слотов.
		idStr::snPrintf( reason, MAX_STRING_CHARS, "#str_07140" );
		// [EN] Retry later. / [RU] Повторить позже.
		return ALLOW_NOTYET;
	}

	// [EN] Server full compared to si_maxPlayers? / [RU] Сервер полон по si_maxPlayers?
	if ( numClients >= serverInfo.GetInt( "si_maxPlayers" ) ) {
		// [EN] Localized reason: server full. / [RU] Локализованная причина: сервер заполнен.
		idStr::snPrintf( reason, MAX_STRING_CHARS, "#str_07141" );
		// [EN] Retry later. / [RU] Повторить позже.
		return ALLOW_NOTYET;
	}

	// [EN] Password usage disabled? / [RU] Использование пароля отключено?
	if ( !cvarSystem->GetCVarBool( "si_usepass" ) ) {
		// [EN] Allow connection without password. / [RU] Разрешить подключение без пароля.
		return ALLOW_YES;
	}

	// [EN] Read server password cvar string. / [RU] Прочитать строку пароля сервера.
	const char *pass = cvarSystem->GetCVarString( "g_password" );
	// [EN] Password cvar empty? / [RU] Пароль пуст?
	if ( pass[ 0 ] == '\0' ) {
		// [EN] Warn server console about misconfiguration. / [RU] Предупредить консоль сервера о настройке.
		common->Warning( "si_usepass is set but g_password is empty" );
		// [EN] Also say the warning in game chat. / [RU] Также сказать предупреждение в чат игры.
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, "say si_usepass is set but g_password is empty" );
		// [EN] Existing comment translated: avoids a silent misconfigured state. / [RU] Перевод комментария: чтобы не было молчаливой поломанной конфигурации.
		// avoids silent misconfigured state
		// [EN] Localized reason: password misconfigured. / [RU] Локализованная причина: пароль настроен неверно.
		idStr::snPrintf( reason, MAX_STRING_CHARS, "#str_07142" );
		// [EN] Retry later. / [RU] Повторить позже.
		return ALLOW_NOTYET;
	}

	// [EN] idStr::Cmp returns 0 when passwords equal. / [RU] idStr::Cmp возвращает 0 при совпадении паролей.
	if ( !idStr::Cmp( pass, password ) ) {
		// [EN] Correct password: allow. / [RU] Верный пароль: разрешить.
		return ALLOW_YES;
	}

	// [EN] Localized reason: bad password. / [RU] Локализованная причина: неверный пароль.
	idStr::snPrintf( reason, MAX_STRING_CHARS, "#str_07143" );
	// [EN] Log rejected client GUID/IP. / [RU] Записать GUID/IP отклонённого клиента.
	Printf( "Rejecting client %s from IP %s: invalid password\n", guid, IP );
	// [EN] Return bad-password decision. / [RU] Вернуть отказ из-за пароля.
	return ALLOW_BADPASS;
}

/*
================
idGameLocal::ServerClientConnect
================
*/
/*
================
[EN] idGameLocal::ServerClientConnect: server hook when a client slot connects.
     Deletes any leftover "parasite" entity in the slot, clears userInfo for
     the slot, notifies multiplayer game logic and logs the connection. Keeps
     a reconnect from inheriting the previous player/bot entity and stale
     user info.
[RU] idGameLocal::ServerClientConnect: серверный хук подключения клиента.
     Удаляет оставшуюся «паразитную» сущность в слоте, очищает userInfo,
     уведомляет мультиплеерную логику и пишет лог. Не даёт переподключению
     унаследовать старую сущность игрока/бота и старые user info.
@param clientNum [EN] Client slot / [RU] Слот клиента
@param guid [EN] Client GUID / [RU] GUID клиента
================
*/
void idGameLocal::ServerClientConnect( int clientNum, const char *guid ) {
	// [EN] Existing comment translated: make sure no parasite entity is left. / [RU] Перевод комментария: убедиться, что не осталось лишней сущности.
	// make sure no parasite entity is left
	// [EN] Entity already occupying this client slot? / [RU] Сущность уже занимает слот?
	if ( entities[ clientNum ] ) {
		// [EN] Debug log about removing old player entity. / [RU] Отладочный лог удаления старой сущности игрока.
		common->DPrintf( "ServerClientConnect: remove old player entity\n" );
		// [EN] Delete the old entity to free the slot. / [RU] Удалить старую сущность, освободив слот.
		delete entities[ clientNum ];
	}
	// [EN] Clear stored user info for this slot. / [RU] Очистить user info этого слота.
	userInfo[ clientNum ].Clear();
	// [EN] Notify multiplayer game of client connection. / [RU] Уведомить мультиплеерную игру о подключении.
	mpGame.ServerClientConnect( clientNum );
	// [EN] Log connected client number. / [RU] Записать номер подключённого клиента.
	Printf( "client %d connected.\n", clientNum );
}

/*
================
idGameLocal::ServerClientBegin
================
*/
/*
================
[EN] idGameLocal::ServerClientBegin: starts a connected client's game session.
     Initializes the client declaration remap table, sends the very first
     reliable message INIT_DECL_REMAP, spawns the player entity, notifies
     mpGame.EnterGame if this is the local listen-server client, and broadcasts
     SPAWN_PLAYER with client slot and spawnId to all clients. Wrong order or
     missing message causes client decl mapping failures or double-spawned
     players.
[RU] idGameLocal::ServerClientBegin: запускает игровую сессию подключённого
     клиента. Инициализирует таблицу переназначения деклараций, шлёт первое
     надёжное сообщение INIT_DECL_REMAP, спавнит игрока, вызывает
     mpGame.EnterGame для локального listen-клиента и рассылает SPAWN_PLAYER
     со слотом и spawnId всем клиентам. Неверный порядок или пропуск сообщения
     ломает сопоставление деклараций или двоит игроков.
@param clientNum [EN] Client slot that begins play / [RU] Слот начинающего игру клиента
================
*/
void idGameLocal::ServerClientBegin( int clientNum ) {
	// [EN] Local reliable message encoder. / [RU] Локальный кодировщик сообщения.
	idBitMsg	outMsg;
	// [EN] Local message buffer. / [RU] Локальный буфер сообщения.
	byte		msgBuf[MAX_GAME_MESSAGE_SIZE];

	// [EN] Existing comment translated: initialize the declaration remap for this client. / [RU] Перевод комментария: инициализировать таблицу переназначения деклараций клиента.
	// initialize the decl remap
	// [EN] Build server-side remap table for clientNum. / [RU] Построить серверную таблицу переназначения для clientNum.
	InitClientDeclRemap( clientNum );

	// [EN] Existing comment translated: send INIT_DECL_REMAP to the client; this is always the very first reliable game message. / [RU] Перевод комментария: отправить INIT_DECL_REMAP клиенту; это всегда самое первое надёжное игровое сообщение.
	// send message to initialize decl remap at the client (this is always the very first reliable game message)
	// [EN] Init encoder on buffer. / [RU] Инициализировать кодировщик буфером.
	outMsg.Init( msgBuf, sizeof( msgBuf ) );
	// [EN] Begin bit writing. / [RU] Начать запись бит.
	outMsg.BeginWriting();
	// [EN] Type: initialize client decl remap. / [RU] Тип: инициализация remap деклараций.
	outMsg.WriteByte( GAME_RELIABLE_MESSAGE_INIT_DECL_REMAP );
	// [EN] Send reliably to new client only. / [RU] Отправить надёжно только новому клиенту.
	networkSystem->ServerSendReliableMessage( clientNum, outMsg );

	// [EN] Existing comment translated: spawn the player entity. / [RU] Перевод комментария: заспавнить сущность игрока.
	// spawn the player
	// [EN] Create player entity in client slot. / [RU] Создать сущность игрока в слоте клиента.
	SpawnPlayer( clientNum );
	// [EN] Is this the local listen-server client? / [RU] Это локальный клиент listen-сервера?
	if ( clientNum == localClientNum ) {
		// [EN] Notify multiplayer game that local player entered. / [RU] Уведомить мультиплеерную игру о входе локального игрока.
		mpGame.EnterGame( clientNum );
	}

	// [EN] Existing comment translated: send message to spawn the player on clients. / [RU] Перевод комментария: отправить сообщение о спавне игрока клиентам.
	// send message to spawn the player at the clients
	// [EN] Re-init encoder. / [RU] Переинициализировать кодировщик.
	outMsg.Init( msgBuf, sizeof( msgBuf ) );
	// [EN] Begin writing. / [RU] Начать запись.
	outMsg.BeginWriting();
	// [EN] Message: spawn player. / [RU] Сообщение: спавн игрока.
	outMsg.WriteByte( GAME_RELIABLE_MESSAGE_SPAWN_PLAYER );
	// [EN] Which client slot to spawn. / [RU] Какой слот клиента спавнить.
	outMsg.WriteByte( clientNum );
	// [EN] Unique spawn id for this player entity. / [RU] Уникальный spawn id сущности игрока.
	outMsg.WriteLong( spawnIds[ clientNum ] );
	// [EN] Broadcast to all clients (-1). / [RU] Разослать всем клиентам (-1).
	networkSystem->ServerSendReliableMessage( -1, outMsg );
}

/*
================
idGameLocal::ServerClientDisconnect
================
*/
/*
================
[EN] idGameLocal::ServerClientDisconnect: cleans up when a client leaves.
     Broadcasts reliable DELETE_ENT carrying packed spawnId+clientNum, frees
     all stored snapshots and entity baseline states of that client, clears
     its PVS bit array, deletes its player entity and notifies mpGame. Prevents
     ghost players, stale entities and memory leaks after disconnect.
[RU] idGameLocal::ServerClientDisconnect: уборка при уходе клиента. Рассылает
     надёжное DELETE_ENT с упакованным spawnId+clientNum, освобождает все
     снапшоты и базовые состояния сущностей этого клиента, очищает его PVS,
     удаляет сущность игрока и уведомляет mpGame. Не даёт остаться «призракам»,
     старым сущностям и утечкам после отключения.
@param clientNum [EN] Disconnecting client slot / [RU] Слот отключающегося клиента
================
*/
void idGameLocal::ServerClientDisconnect( int clientNum ) {
	// [EN] Local entity loop index. / [RU] Локальный индекс цикла сущностей.
	int			i;
	// [EN] Local reliable message encoder. / [RU] Локальный кодировщик сообщения.
	idBitMsg	outMsg;
	// [EN] Local message buffer. / [RU] Локальный буфер сообщения.
	byte		msgBuf[MAX_GAME_MESSAGE_SIZE];

	// [EN] Init message buffer. / [RU] Инициализировать буфер.
	outMsg.Init( msgBuf, sizeof( msgBuf ) );
	// [EN] Begin packet writing. / [RU] Начать запись пакета.
	outMsg.BeginWriting();
	// [EN] Message: delete entity. / [RU] Сообщение: удалить сущность.
	outMsg.WriteByte( GAME_RELIABLE_MESSAGE_DELETE_ENT );
	// [EN] Pack spawnId in high bits and client slot in low GENTITYNUM_BITS, as GetSpawnId expects; existing inline comment "see GetSpawnId" translated. / [RU] Упаковать spawnId в старших битах и слот клиента в младших GENTITYNUM_BITS, как ожидает GetSpawnId; перевод встроенного комментария "see GetSpawnId".
	outMsg.WriteBits( ( spawnIds[ clientNum ] << GENTITYNUM_BITS ) | clientNum, 32 ); // see GetSpawnId
	// [EN] Broadcast deletion to every client. / [RU] Разослать удаление всем клиентам.
	networkSystem->ServerSendReliableMessage( -1, outMsg );

	// [EN] Existing comment translated: free snapshots stored for this client. / [RU] Перевод комментария: освободить снапшоты, сохранённые для клиента.
	// free snapshots stored for this client
	// [EN] Free all snapshots with sequence < 0x7FFFFFFF (all). / [RU] Освободить все снапшоты с sequence < 0x7FFFFFFF (то есть все).
	FreeSnapshotsOlderThanSequence( clientNum, 0x7FFFFFFF );

	// [EN] Existing comment translated: free entity states stored for this client. / [RU] Перевод комментария: освободить состояния сущностей этого клиента.
	// free entity states stored for this client
	// [EN] Walk all possible entity slots. / [RU] Пройти по всем слотам сущностей.
	for ( i = 0; i < MAX_GENTITIES; i++ ) {
		// [EN] Baseline state exists for slot i? / [RU] Есть базовое состояние для слота i?
		if ( clientEntityStates[ clientNum ][ i ] ) {
			// [EN] Return state to block allocator. / [RU] Вернуть состояние в блочный аллокатор.
			entityStateAllocator.Free( clientEntityStates[ clientNum ][ i ] );
			// [EN] Clear pointer to avoid double free. / [RU] Обнулить указатель, чтобы не было двойного free.
			clientEntityStates[ clientNum ][ i ] = NULL;
		}
	}

	// [EN] Existing comment translated: clear the client PVS. / [RU] Перевод комментария: очистить PVS клиента.
	// clear the client PVS
	// [EN] Zero PVS bit array of this client. / [RU] Обнулить PVS-массив клиента.
	memset( clientPVS[ clientNum ], 0, sizeof( clientPVS[ clientNum ] ) );

	// [EN] Existing comment translated: delete the player entity. / [RU] Перевод комментария: удалить сущность игрока.
	// delete the player entity
	// [EN] Delete player entity in this slot. / [RU] Удалить сущность игрока слота.
	delete entities[ clientNum ];

	// [EN] Notify multiplayer game that client disconnected. / [RU] Уведомить мультиплеерную игру об отключении клиента.
	mpGame.DisconnectClient( clientNum );

}

/*
================
idGameLocal::ServerWriteInitialReliableMessages

  Send reliable messages to initialize the client game up to a certain initial state.
================
*/
/*
================
[EN] idGameLocal::ServerWriteInitialReliableMessages: sends reliable messages
     that bring a newly connected client up to the current game state: tells
     it to spawn every other connected player, replays all queued saved entity
     events, sends current render portal states for opened doors, then lets
     mpGame append its own initial reliable messages. Existing banner comment
     translated: reliable messages initialize the client game up to an initial
     state. Missing any of these leaves the joining player with missing
     players/events/portal visibility.
[RU] idGameLocal::ServerWriteInitialReliableMessages: шлёт надёжные сообщения,
     догоняющие нового клиента до текущего состояния: спавн остальных игроков,
     повтор всех сохранённых событий сущностей, текущие состояния порталов
     (открытые двери), затем mpGame добавляет свои начальные сообщения.
     Перевод баннера: надёжные сообщения инициализируют клиентскую игру до
     начального состояния. Пропуск оставит клиента без игроков/событий/
     видимости порталов.
@param clientNum [EN] Newly connected client slot / [RU] Слот нового клиента
================
*/
void idGameLocal::ServerWriteInitialReliableMessages( int clientNum ) {
	// [EN] Local loop index. / [RU] Локальный индекс цикла.
	int			i;
	// [EN] Local reliable message encoder. / [RU] Локальный кодировщик сообщения.
	idBitMsg	outMsg;
	// [EN] Local message buffer. / [RU] Локальный буфер сообщения.
	byte		msgBuf[MAX_GAME_MESSAGE_SIZE];
	// [EN] Local pointer for iterating saved events. / [RU] Локальный указатель для обхода сохранённых событий.
	entityNetEvent_t *event;

	// [EN] Existing comment translated: spawn players already connected. / [RU] Перевод комментария: заспавнить уже подключённых игроков.
	// spawn players
	// [EN] Walk all client slots. / [RU] Пройти по всем слотам клиентов.
	for ( i = 0; i < MAX_CLIENTS; i++ ) {
		// [EN] Skip empty slots and the newly joined client itself. / [RU] Пропустить пустые слоты и самого нового клиента.
		if ( entities[i] == NULL || i == clientNum ) {
			// [EN] Next slot. / [RU] Следующий слот.
			continue;
		}
		// [EN] Init encoder. / [RU] Инициализировать кодировщик.
		outMsg.Init( msgBuf, sizeof( msgBuf ) );
		// [EN] Start writing. / [RU] Начать запись.
		outMsg.BeginWriting( );
		// [EN] Message: spawn player. / [RU] Сообщение: спавн игрока.
		outMsg.WriteByte( GAME_RELIABLE_MESSAGE_SPAWN_PLAYER );
		// [EN] Slot of that other player. / [RU] Слот другого игрока.
		outMsg.WriteByte( i );
		// [EN] Spawn id matching server state. / [RU] Spawn id, совпадающий с сервером.
		outMsg.WriteLong( spawnIds[ i ] );
		// [EN] Send reliably to the new client only. / [RU] Отправить надёжно только новому клиенту.
		networkSystem->ServerSendReliableMessage( clientNum, outMsg );
	}

	// [EN] Existing comment translated: send all saved events. / [RU] Перевод комментария: отправить все сохранённые события.
	// send all saved events
	// [EN] Walk saved event queue from oldest to newest. / [RU] Обойти очередь сохранённых событий от старых к новым.
	for ( event = savedEventQueue.Start(); event; event = event->next ) {
		// [EN] Init encoder for this event. / [RU] Инициализировать кодировщик события.
		outMsg.Init( msgBuf, sizeof( msgBuf ) );
		// [EN] Begin writing. / [RU] Начать запись.
		outMsg.BeginWriting();
		// [EN] Message: entity event. / [RU] Сообщение: событие сущности.
		outMsg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
		// [EN] Entity spawn id (32 bits). / [RU] Spawn id сущности (32 бита).
		outMsg.WriteBits( event->spawnId, 32 );
		// [EN] Event id byte. / [RU] Байт id события.
		outMsg.WriteByte( event->event );
		// [EN] Event timestamp. / [RU] Временная метка события.
		outMsg.WriteLong( event->time );
		// [EN] Parameter byte count using minimal bit width. / [RU] Размер параметров в байтах минимальным числом бит.
		outMsg.WriteBits( event->paramsSize, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
		// [EN] Event has parameters? / [RU] У события есть параметры?
		if ( event->paramsSize ) {
			// [EN] Copy raw parameter bytes. / [RU] Записать сырые байты параметров.
			outMsg.WriteData( event->paramsBuf, event->paramsSize );
		}

		// [EN] Send event reliably to new client. / [RU] Отправить событие надёжно новому клиенту.
		networkSystem->ServerSendReliableMessage( clientNum, outMsg );
	}

	// [EN] Existing comment translated: update portals for opened doors. / [RU] Перевод комментария: обновить состояния порталов открытых дверей.
	// update portals for opened doors
	// [EN] Number of render portals in current map. / [RU] Число порталов рендера на карте.
	int numPortals = gameRenderWorld->NumPortals();
	// [EN] Init portal state message. / [RU] Инициализировать сообщение состояний порталов.
	outMsg.Init( msgBuf, sizeof( msgBuf ) );
	// [EN] Begin writing. / [RU] Начать запись.
	outMsg.BeginWriting();
	// [EN] Message: all portal states. / [RU] Сообщение: все состояния порталов.
	outMsg.WriteByte( GAME_RELIABLE_MESSAGE_PORTALSTATES );
	// [EN] Write portal count. / [RU] Записать число порталов.
	outMsg.WriteLong( numPortals );
	// [EN] Loop over portal handles 1..numPortals. / [RU] Цикл по дескрипторам порталов 1..numPortals.
	for ( i = 0; i < numPortals; i++ ) {
		// [EN] Write packed portal blocking state bits. / [RU] Записать упакованные биты блокировки портала.
		outMsg.WriteBits( gameRenderWorld->GetPortalState( (qhandle_t) (i+1) ) , NUM_RENDER_PORTAL_BITS );
	}
	// [EN] Send portal states reliably to new client (prevents closed doors appearing open). / [RU] Отправить состояния порталов новому клиенту (иначе закрытые двери могут казаться открытыми).
	networkSystem->ServerSendReliableMessage( clientNum, outMsg );

	// [EN] Let multiplayer game send its own initial reliable state (scores, rules, etc.). / [RU] Пусть мультиплеер пошлёт своё начальное состояние (счёт, правила и т.п.).
	mpGame.ServerWriteInitialReliableMessages( clientNum );
}

/*
================
idGameLocal::SaveEntityNetworkEvent
================
*/
/*
================
[EN] idGameLocal::SaveEntityNetworkEvent: stores an entity network event in
     savedEventQueue so a client connecting later can receive it. Captures
     entity spawn id via GetSpawnId, event id, current game time and copies
     optional idBitMsg payload into fixed paramsBuf; marks zero payload when
     msg is NULL. Enqueues with OUTOFORDER_IGNORE (append in call order).
     Affects late joiners seeing scripted events/messages.
[RU] idGameLocal::SaveEntityNetworkEvent: сохраняет сетевое событие сущности в
     savedEventQueue, чтобы поздно подключившийся клиент его получил.
     Запоминает spawn id через GetSpawnId, id события, текущее время игры и
     копирует необязательные данные idBitMsg в paramsBuf (0 если msg NULL).
     Добавляет с OUTOFORDER_IGNORE (в порядке вызовов). Влияет на поздних
     клиентов, которые должны увидеть скриптовые события/сообщения.
@param ent [EN] Entity that generated the event / [RU] Сущность-источник события
@param eventId [EN] Event identifier / [RU] Идентификатор события
@param msg [EN] Optional event parameters / [RU] Необязательные параметры события
================
*/
void idGameLocal::SaveEntityNetworkEvent( const idEntity *ent, int eventId, const idBitMsg *msg ) {
	// [EN] Local pointer to allocated queue event. / [RU] Локальный указатель на выделенное событие.
	entityNetEvent_t *event;

	// [EN] Allocate event node from queue allocator. / [RU] Выделить узел события из аллокатора очереди.
	event = savedEventQueue.Alloc();
	// [EN] Pack entity spawn id (entity number + spawn count). / [RU] Упаковать spawn id сущности (номер + счётчик спавнов).
	event->spawnId = GetSpawnId( ent );
	// [EN] Store event id. / [RU] Запомнить id события.
	event->event = eventId;
	// [EN] Store current game time as event time. / [RU] Запомнить текущее игровое время события.
	event->time = time;
	// [EN] Optional payload message provided? / [RU] Переданы необязательные данные?
	if ( msg ) {
		// [EN] Payload size in bytes. / [RU] Размер данных в байтах.
		event->paramsSize = msg->GetSize();
		// [EN] Copy raw payload bytes into event buffer. / [RU] Скопировать сырые байты данных в буфер события.
		memcpy( event->paramsBuf, msg->GetData(), msg->GetSize() );
	// [EN] No payload message. / [RU] Данных нет.
	} else {
		// [EN] Zero parameter size. / [RU] Нулевой размер параметров.
		event->paramsSize = 0;
	}

	// [EN] Append event to saved queue without reordering. / [RU] Добавить событие в очередь сохранённых без переупорядочивания.
	savedEventQueue.Enqueue( event, idEventQueue::OUTOFORDER_IGNORE );
}

/*
================
idGameLocal::FreeSnapshotsOlderThanSequence
================
*/
/*
================
[EN] idGameLocal::FreeSnapshotsOlderThanSequence: walks the per-client linked
     list of stored snapshots and frees every snapshot whose sequence number is
     less than the given threshold. For each freed snapshot it also frees all
     linked entityState_t nodes to entityStateAllocator, re-links the list and
     returns the snapshot to snapshotAllocator. Keeps memory bounded and drops
     obsolete history that can no longer be a delta base.
[RU] idGameLocal::FreeSnapshotsOlderThanSequence: обходит список сохранённых
     снапшотов клиента и освобождает все с sequence меньше порога. Для каждого
     освобождает связанные узлы entityState_t в entityStateAllocator, чинит
     связи списка и возвращает снапшот в snapshotAllocator. Ограничивает память
     и удаляет устаревшую историю, уже не нужную как база дельт.
@param clientNum [EN] Client slot / [RU] Слот клиента
@param sequence [EN] Free snapshots with sequence < this value / [RU] Освободить снапшоты с sequence < этого значения
================
*/
void idGameLocal::FreeSnapshotsOlderThanSequence( int clientNum, int sequence ) {
	// [EN] Local pointers: current, previous kept and next snapshot in list. / [RU] Локальные указатели: текущий, предыдущий оставленный и следующий снапшот.
	snapshot_t *snapshot, *lastSnapshot, *nextSnapshot;
	// [EN] Local pointer to entity state node being freed. / [RU] Локальный указатель на освобождаемый узел состояния.
	entityState_t *state;

	// [EN] Walk snapshots from head, keeping pointer to previous kept node. / [RU] Обойти снапшоты с головы, храня указатель на предыдущий оставленный.
	for ( lastSnapshot = NULL, snapshot = clientSnapshots[clientNum]; snapshot; snapshot = nextSnapshot ) {
		// [EN] Save next pointer before possibly freeing current snapshot. / [RU] Сохранить следующий указатель до возможного освобождения.
		nextSnapshot = snapshot->next;
		// [EN] Snapshot older than threshold? / [RU] Снапшот старше порога?
		if ( snapshot->sequence < sequence ) {
			// [EN] Free all entity states attached to this snapshot. / [RU] Освободить все состояния сущностей этого снапшота.
			for ( state = snapshot->firstEntityState; state; state = snapshot->firstEntityState ) {
				// [EN] Unlink head entity state. / [RU] Отцепить головной узел состояния.
				snapshot->firstEntityState = snapshot->firstEntityState->next;
				// [EN] Return state node to allocator. / [RU] Вернуть узел состояния в аллокатор.
				entityStateAllocator.Free( state );
			}
			// [EN] Previous kept snapshot exists? / [RU] Есть предыдущий оставленный снапшот?
			if ( lastSnapshot ) {
				// [EN] Bypass freed snapshot in linked list. / [RU] Обойти освобождённый снапшот в списке.
				lastSnapshot->next = snapshot->next;
			// [EN] No previous kept snapshot: freed snapshot was the list head. / [RU] Предыдущего оставленного нет: освобождённый снапшот был головой списка.
			} else {
				// [EN] Advance client snapshot head to next snapshot. / [RU] Сдвинуть голову списка снапшотов клиента на следующий.
				clientSnapshots[clientNum] = snapshot->next;
			}
			// [EN] Return snapshot node to allocator. / [RU] Вернуть узел снапшота в аллокатор.
			snapshotAllocator.Free( snapshot );
		// [EN] Snapshot is new enough to keep. / [RU] Снапшот достаточно новый, оставить.
		} else {
			// [EN] Remember current as previous kept for next iteration. / [RU] Запомнить текущий как предыдущий оставленный.
			lastSnapshot = snapshot;
		}
	}
}

/*
================
idGameLocal::ApplySnapshot
================
*/
/*
================
[EN] idGameLocal::ApplySnapshot: makes a stored snapshot the active client
     baseline. First drops older snapshots, then searches list for exact
     sequence; when found, moves every entityState_t from snapshot into
     clientEntityStates[clientNum] (freeing replaced baselines), copies PVS
     bit array, unlinks and frees the snapshot record and returns true. If
     sequence is not found returns false. On the client this is how received
     snapshots become the delta baseline for prediction/rendering.
[RU] idGameLocal::ApplySnapshot: делает сохранённый снапшот активной базой
     клиента. Сначала удаляет старые снапшоты, затем ищет точный sequence; при
     находке переносит все entityState_t в clientEntityStates[clientNum]
     (освобождая старые базы), копирует PVS-биты, отцепляет и освобождает
     запись снапшота и возвращает true. Если sequence не найден — false. Так на
     клиенте полученный снапшот становится базой дельт для предсказания/рендера.
@param clientNum [EN] Client slot / [RU] Слот клиента
@param sequence [EN] Snapshot sequence to apply / [RU] Sequence применяемого снапшота
@return [EN] true if snapshot was found and applied / [RU] true если снапшот найден и применён
================
*/
bool idGameLocal::ApplySnapshot( int clientNum, int sequence ) {
	// [EN] Local list traversal pointers. / [RU] Локальные указатели обхода списка.
	snapshot_t *snapshot, *lastSnapshot, *nextSnapshot;
	// [EN] Local entity state pointer. / [RU] Локальный указатель состояния сущности.
	entityState_t *state;

	// [EN] Drop snapshots older than requested sequence first. / [RU] Сначала удалить снапшоты старее запрошенного sequence.
	FreeSnapshotsOlderThanSequence( clientNum, sequence );

	// [EN] Walk stored snapshots from head. / [RU] Обойти снапшоты с головы.
	for ( lastSnapshot = NULL, snapshot = clientSnapshots[clientNum]; snapshot; snapshot = nextSnapshot ) {
		// [EN] Preserve next pointer before unlink/free. / [RU] Сохранить следующий до отцепления/освобождения.
		nextSnapshot = snapshot->next;
		// [EN] Exact snapshot sequence found? / [RU] Найден точный sequence?
		if ( snapshot->sequence == sequence ) {
			// [EN] Move every entity state from snapshot to client's baseline array. / [RU] Перенести все состояния снапшота в базовый массив клиента.
			for ( state = snapshot->firstEntityState; state; state = state->next ) {
				// [EN] Old baseline exists for this entity number? / [RU] Старая база для этого номера существует?
				if ( clientEntityStates[clientNum][state->entityNumber] ) {
					// [EN] Free replaced old baseline. / [RU] Освободить заменяемую старую базу.
					entityStateAllocator.Free( clientEntityStates[clientNum][state->entityNumber] );
				}
				// [EN] Store new baseline for entity. / [RU] Сохранить новую базу сущности.
				clientEntityStates[clientNum][state->entityNumber] = state;
			}
			// [EN] Copy snapshot PVS visibility bits to active client PVS. / [RU] Скопировать PVS-биты снапшота в активный PVS клиента.
			memcpy( clientPVS[clientNum], snapshot->pvs, sizeof( snapshot->pvs ) );
			// [EN] Previous snapshot in list exists? / [RU] Есть предыдущий снапшот в списке?
			if ( lastSnapshot ) {
				// [EN] Unlink applied snapshot from middle/tail. / [RU] Отцепить применённый снапшот из середины/хвоста.
				lastSnapshot->next = nextSnapshot;
			// [EN] Applied snapshot was the list head. / [RU] Применённый снапшот был головой списка.
			} else {
				// [EN] Advance client snapshot head to next snapshot. / [RU] Сдвинуть голову списка снапшотов клиента на следующий.
				clientSnapshots[clientNum] = nextSnapshot;
			}
			// [EN] Free applied snapshot record. / [RU] Освободить запись применённого снапшота.
			snapshotAllocator.Free( snapshot );
			// [EN] Report success. / [RU] Сообщить об успехе.
			return true;
		// [EN] Not matching sequence. / [RU] Sequence не совпал.
		} else {
			// [EN] Keep traversal previous pointer. / [RU] Обновить предыдущий указатель обхода.
			lastSnapshot = snapshot;
		}
	}

	// [EN] Requested snapshot was not found. / [RU] Запрошенный снапшот не найден.
	return false;
}

/*
================
idGameLocal::WriteGameStateToSnapshot
================
*/
/*
================
[EN] idGameLocal::WriteGameStateToSnapshot: writes global game shader
     parameters (MAX_GLOBAL_SHADER_PARMS floats) and delegates multiplayer
     game state serialization to mpGame.WriteToSnapshot(delta). Mirrors
     ReadGameStateFromSnapshot; ensures global effects and scores/rules stay
     synchronized in snapshots.
[RU] idGameLocal::WriteGameStateToSnapshot: пишет глобальные параметры шейдера
     игры (MAX_GLOBAL_SHADER_PARMS float) и передаёт сериализацию состояния
     мультиплеера в mpGame.WriteToSnapshot(delta). Зеркало
     ReadGameStateFromSnapshot; синхронизирует глобальные эффекты и счёт/правила.
@param msg [EN] Snapshot delta writer / [RU] Дельта-писатель снапшота
================
*/
void idGameLocal::WriteGameStateToSnapshot( idBitMsgDelta &msg ) const {
	// [EN] Local loop index. / [RU] Локальный индекс цикла.
	int i;

	// [EN] Loop over all global shader parameter slots. / [RU] Цикл по слотам глобальных параметров шейдера.
	for( i = 0; i < MAX_GLOBAL_SHADER_PARMS; i++ ) {
		// [EN] Delta-write global shader parameter i. / [RU] Записать дельтой глобальный параметр i.
		msg.WriteFloat( globalShaderParms[i] );
	}

	// [EN] Write multiplayer game state into the same delta. / [RU] Записать состояние мультиплеера в ту же дельту.
	mpGame.WriteToSnapshot( msg );
}

/*
================
idGameLocal::ReadGameStateFromSnapshot
================
*/
/*
================
[EN] idGameLocal::ReadGameStateFromSnapshot: reads global shader parameters
     from a snapshot delta and lets mpGame.ReadFromSnapshot restore
     multiplayer rules/scores. Mirror of WriteGameStateToSnapshot; keeps
     client global visual parameters and match state in sync with server.
[RU] idGameLocal::ReadGameStateFromSnapshot: читает глобальные параметры шейдера
     из дельты снапшота и вызывает mpGame.ReadFromSnapshot для правил/счёта.
     Зеркало WriteGameStateToSnapshot; синхронизирует глобальные визуальные
     параметры и состояние матча на клиенте с сервером.
@param msg [EN] Snapshot delta reader / [RU] Дельта-читатель снапшота
================
*/
void idGameLocal::ReadGameStateFromSnapshot( const idBitMsgDelta &msg ) {
	// [EN] Local loop index. / [RU] Локальный индекс цикла.
	int i;

	// [EN] Loop over global shader parameters. / [RU] Цикл по глобальным параметрам шейдера.
	for( i = 0; i < MAX_GLOBAL_SHADER_PARMS; i++ ) {
		// [EN] Delta-read parameter i. / [RU] Прочитать дельтой параметр i.
		globalShaderParms[i] = msg.ReadFloat();
	}

	// [EN] Read multiplayer game state from same delta. / [RU] Прочитать состояние мультиплеера из той же дельты.
	mpGame.ReadFromSnapshot( msg );
}

/*
================
idGameLocal::ServerWriteSnapshot

  Write a snapshot of the current game state for the given client.
================
*/
/*
================
[EN] idGameLocal::ServerWriteSnapshot: builds and sends one snapshot for a
     client. Existing banner was "Write a snapshot of the current game state
     for the given client." Chooses the player or spectated player, drops old
     snapshots (sequence-64), allocates a snapshot record and computes PVS
     source areas from the spectated player's physics bounds. For every
     spawned entity in PVS (or the client itself) marks PVS bits; skips
     fl.networkSync==false; delta-writes spawnId, entity type number,
     entityDef number and ent->WriteToSnapshot into new baseline state; if
     nothing changed restores message write position and frees the new state,
     otherwise chains it into the snapshot. Ends entity block with
     ENTITYNUM_NONE, writes PVS deltas (optionally raw PVS with ASYNC_WRITE_PVS),
     frees PVS handle, appends game/player state using ENTITYNUM_NONE slot,
     copies PVS bytes for client visibility list and reverses int byte order.
[RU] idGameLocal::ServerWriteSnapshot: формирует и шлёт снапшот клиенту.
     Баннер: «Записать снапшот текущего состояния игры для клиента». Выбирает
     игрока или наблюдаемого, удаляет старые снапшоты (sequence-64), выделяет
     запись снапшота и считает PVS-области по bounds физики наблюдаемого. Для
     каждой заспавненной сущности в PVS (или самого клиента) ставит бит PVS;
     пропускает fl.networkSync==false; дельтой пишет spawnId, номер типа,
     номер entityDef и ent->WriteToSnapshot в новое базовое состояние; если
     изменений нет, откатывает позицию сообщения и освобождает состояние,
     иначе добавляет его в снапшот. Завершает список ENTITYNUM_NONE, пишет
     дельты PVS (или сырой PVS при ASYNC_WRITE_PVS), освобождает PVS, добавляет
     состояние игры/игрока в слот ENTITYNUM_NONE, копирует PVS-байты для
     видимости и разворачивает байты int.
@param clientNum [EN] Target client slot / [RU] Слот клиента-получателя
@param sequence [EN] Snapshot sequence number / [RU] Номер последовательности снапшота
@param msg [EN] Output bit message / [RU] Выходное битовое сообщение
@param clientInPVS [EN] Output buffer for PVS client bits / [RU] Выходной буфер PVS-битов клиентов
@param numPVSClients [EN] Number of client bits to copy / [RU] Число копируемых битов клиентов
================
*/
void idGameLocal::ServerWriteSnapshot( int clientNum, int sequence, idBitMsg &msg, byte *clientInPVS, int numPVSClients ) {
	// [EN] Locals: loop index, saved message size/bit position. / [RU] Локальные: индекс, сохранённые размер и битовая позиция сообщения.
	int i, msgSize, msgWriteBit;
	// [EN] Local pointers: client player and actually spectated player (default NULL). / [RU] Локальные указатели: игрок клиента и наблюдаемый (по умолчанию NULL).
	idPlayer *player, *spectated = NULL;
	// [EN] Local entity iterator. / [RU] Локальный итератор сущностей.
	idEntity *ent;
	// [EN] Local PVS handle for this snapshot. / [RU] Локальный PVS-дескриптор снапшота.
	pvsHandle_t pvsHandle;
	// [EN] Local delta writer/reader over message. / [RU] Локальный дельта-кодировщик сообщения.
	idBitMsgDelta deltaMsg;
	// [EN] Local allocated snapshot record. / [RU] Локальная выделенная запись снапшота.
	snapshot_t *snapshot;
	// [EN] Local pointers to old/new entity baseline states. / [RU] Локальные указатели старых/новых базовых состояний.
	entityState_t *base, *newBase;
	// [EN] Local PVS source area count and area array. / [RU] Локальные число и массив исходных PVS-областей.
	int numSourceAreas, sourceAreas[ idEntity::MAX_PVS_AREAS ];

	// [EN] Get client player entity (may be NULL). / [RU] Получить сущность игрока клиента (может быть NULL).
	player = static_cast<idPlayer *>( entities[ clientNum ] );
	// [EN] No player entity in slot? / [RU] Нет сущности игрока в слоте?
	if ( !player ) {
		// [EN] Nothing to snapshot for empty slot. / [RU] Для пустого слота снапшот не нужен.
		return;
	}
	// [EN] Player is spectating another valid client? / [RU] Игрок наблюдает другого существующего клиента?
	if ( player->spectating && player->spectator != clientNum && entities[ player->spectator ] ) {
		// [EN] Snapshot from spectated player's point of view. / [RU] Снапшот с точки зрения наблюдаемого игрока.
		spectated = static_cast< idPlayer * >( entities[ player->spectator ] );
	// [EN] Otherwise normal player. / [RU] Иначе обычный игрок.
	} else {
		// [EN] Spectate self. / [RU] Наблюдать себя.
		spectated = player;
	}

	// [EN] Existing comment translated: free too old snapshots. / [RU] Перевод комментария: освободить слишком старые снапшоты.
	// free too old snapshots
	// [EN] Keep only last 64 sequences for this client. / [RU] Оставить только последние 64 sequence клиента.
	FreeSnapshotsOlderThanSequence( clientNum, sequence - 64 );

	// [EN] Existing comment translated: allocate new snapshot. / [RU] Перевод комментария: выделить новый снапшот.
	// allocate new snapshot
	// [EN] Take snapshot node from allocator. / [RU] Взять запись снапшота из аллокатора.
	snapshot = snapshotAllocator.Alloc();
	// [EN] Store sequence. / [RU] Сохранить sequence.
	snapshot->sequence = sequence;
	// [EN] Empty entity state list. / [RU] Пустой список состояний сущностей.
	snapshot->firstEntityState = NULL;
	// [EN] Push snapshot to head of client snapshot list. / [RU] Поместить снапшот в голову списка клиента.
	snapshot->next = clientSnapshots[clientNum];
	// [EN] Update client list head. / [RU] Обновить голову списка клиента.
	clientSnapshots[clientNum] = snapshot;
	// [EN] Zero snapshot PVS bits. / [RU] Обнулить PVS-биты снапшота.
	memset( snapshot->pvs, 0, sizeof( snapshot->pvs ) );

	// [EN] Existing comment translated: get PVS for this player. / [RU] Перевод комментария: получить PVS для этого игрока.
	// get PVS for this player
	// [EN] Existing comment translated: don't use PVSAreas for networking because PVSAreas depends on animations (and md5 bounds) that are not synchronized. / [RU] Перевод комментария: не использовать PVSAreas в сети, так как PVSAreas зависит от анимаций (и md5-границ), которые не синхронизированы.
	// don't use PVSAreas for networking - PVSAreas depends on animations (and md5 bounds), which are not synchronized
	// [EN] Find PVS source areas containing spectated player's absolute bounds. / [RU] Найти исходные PVS-области по абсолютным границам наблюдаемого игрока.
	numSourceAreas = gameRenderWorld->BoundsInAreas( spectated->GetPlayerPhysics()->GetAbsBounds(), sourceAreas, idEntity::MAX_PVS_AREAS );
	// [EN] Setup current PVS handle for those areas. / [RU] Настроить PVS-дескриптор для этих областей.
	pvsHandle = gameLocal.pvs.SetupCurrentPVS( sourceAreas, numSourceAreas, PVS_NORMAL );

// [EN] Optional protocol consistency tags enabled? / [RU] Включены необязательные метки согласованности протокола?
#if ASYNC_WRITE_TAGS
	// [EN] Local random generator for per-entity checksum tags. / [RU] Локальный генератор случайных меток для проверки синхронности.
	idRandom tagRandom;
	// [EN] Seed from global random generator. / [RU] Засеять глобальным генератором.
	tagRandom.SetSeed( random.RandomInt() );
	// [EN] Write tag seed to message before entities. / [RU] Записать seed меток в сообщение до сущностей.
	msg.WriteLong( tagRandom.GetSeed() );
// [EN] End ASYNC_WRITE_TAGS seed block. / [RU] Конец блока seed ASYNC_WRITE_TAGS.
#endif

	// [EN] Existing comment translated: create the snapshot entity list. / [RU] Перевод комментария: сформировать список сущностей снапшота.
	// create the snapshot
	// [EN] Walk all spawned entities. / [RU] Обойти все заспавненные сущности.
	for( ent = spawnedEntities.Next(); ent != NULL; ent = ent->spawnNode.Next() ) {

		// [EN] Existing comment translated: if the entity is not in the player PVS. / [RU] Перевод комментария: если сущность не в PVS игрока.
		// if the entity is not in the player PVS
		// [EN] Skip outside PVS unless it is the client's own entity. / [RU] Пропустить вне PVS, кроме собственной сущности клиента.
		if ( !ent->PhysicsTeamInPVS( pvsHandle ) && ent->entityNumber != clientNum ) {
			// [EN] Ignore invisible entity. / [RU] Пропустить невидимую сущность.
			continue;
		}

		// [EN] Existing comment translated: add the entity to snapshot PVS. / [RU] Перевод комментария: добавить сущность в PVS снапшота.
		// add the entity to the snapshot pvs
		// [EN] Set entity's visibility bit in snapshot PVS array. / [RU] Выставить бит видимости сущности в PVS снапшота.
		snapshot->pvs[ ent->entityNumber >> 5 ] |= 1 << ( ent->entityNumber & 31 );

		// [EN] Existing comment translated: if that entity is not marked for network synchronization. / [RU] Перевод комментария: если сущность не помечена для сетевой синхронизации.
		// if that entity is not marked for network synchronization
		// [EN] Still send PVS bit, but skip state serialization. / [RU] Бит PVS всё равно шлётся, но состояние не сериализуется.
		if ( !ent->fl.networkSync ) {
			// [EN] Next entity. / [RU] Следующая сущность.
			continue;
		}

		// [EN] Existing comment translated: save the write state to revert when the entity didn't change at all. / [RU] Перевод комментария: сохранить позицию записи, чтобы откатить её при отсутствии изменений.
		// save the write state to which we can revert when the entity didn't change at all
		// [EN] Save message bit/size position before writing entity. / [RU] Сохранить позицию сообщения перед записью сущности.
		msg.SaveWriteState( msgSize, msgWriteBit );

		// [EN] Existing comment translated: write the entity to the snapshot. / [RU] Перевод комментария: записать сущность в снапшот.
		// write the entity to the snapshot
		// [EN] Write entity number in GENTITYNUM_BITS bits. / [RU] Записать номер сущности GENTITYNUM_BITS битами.
		msg.WriteBits( ent->entityNumber, GENTITYNUM_BITS );

		// [EN] Get old baseline state for this entity, if any. / [RU] Получить старое базовое состояние сущности, если есть.
		base = clientEntityStates[clientNum][ent->entityNumber];
		// [EN] Baseline exists? / [RU] База существует?
		if ( base ) {
			// [EN] Prepare baseline bits for delta reading. / [RU] Подготовить биты базы для чтения дельты.
			base->state.BeginReading();
		}
		// [EN] Allocate new baseline state node. / [RU] Выделить новый узел базового состояния.
		newBase = entityStateAllocator.Alloc();
		// [EN] Remember entity number. / [RU] Запомнить номер сущности.
		newBase->entityNumber = ent->entityNumber;
		// [EN] Init state buffer of new baseline. / [RU] Инициализировать буфер нового состояния.
		newBase->state.Init( newBase->stateBuf, sizeof( newBase->stateBuf ) );
		// [EN] Start writing new baseline bits. / [RU] Начать запись битов новой базы.
		newBase->state.BeginWriting();

		// [EN] Init delta coder between old baseline, new baseline and output message. / [RU] Настроить дельта-кодер между старой базой, новой базой и сообщением.
		deltaMsg.Init( base ? &base->state : NULL, &newBase->state, &msg );

		// [EN] Delta-write lower 32-GENTITYNUM_BITS bits of spawnId. / [RU] Записать дельтой младшие 32-GENTITYNUM_BITS бит spawnId.
		deltaMsg.WriteBits( spawnIds[ ent->entityNumber ], 32 - GENTITYNUM_BITS );
		// [EN] Delta-write entity class type number. / [RU] Записать дельтой номер типа класса сущности.
		deltaMsg.WriteBits( ent->GetType()->typeNum, idClass::GetTypeNumBits() );
		// [EN] Delta-write entityDef number (ServerRemapDecl passes non-material type through). / [RU] Записать дельтой номер entityDef (ServerRemapDecl для не-материала возвращает индекс как есть).
		deltaMsg.WriteBits( ServerRemapDecl( -1, DECL_ENTITYDEF, ent->entityDefNumber ), entityDefBits );

		// [EN] Existing comment translated: write the class specific data to the snapshot. / [RU] Перевод комментария: записать в снапшот данные конкретного класса.
		// write the class specific data to the snapshot
		// [EN] Let entity serialize its own fields into delta. / [RU] Сущность сериализует свои поля в дельту.
		ent->WriteToSnapshot( deltaMsg );

		// [EN] No field changed compared to baseline? / [RU] Ни одно поле не изменилось относительно базы?
		if ( !deltaMsg.HasChanged() ) {
			// [EN] Roll back message to before this entity block. / [RU] Откатить сообщение до начала блока сущности.
			msg.RestoreWriteState( msgSize, msgWriteBit );
			// [EN] Discard unchanged new baseline. / [RU] Выбросить неизменившуюся новую базу.
			entityStateAllocator.Free( newBase );
		// [EN] State changed. / [RU] Состояние изменилось.
		} else {
			// [EN] Link new baseline into snapshot's entity state list. / [RU] Добавить новую базу в список состояний снапшота.
			newBase->next = snapshot->firstEntityState;
			// [EN] Update snapshot list head. / [RU] Обновить голову списка снапшота.
			snapshot->firstEntityState = newBase;

// [EN] Protocol consistency tags enabled: write per-entity random tag. / [RU] Метки согласованности включены: записать случайную метку сущности.
#if ASYNC_WRITE_TAGS
			// [EN] Write random tag word after changed entity. / [RU] Записать случайное слово-метку после изменённой сущности.
			msg.WriteLong( tagRandom.RandomInt() );
// [EN] End ASYNC_WRITE_TAGS per-entity block. / [RU] Конец блока меток сущностей ASYNC_WRITE_TAGS.
#endif
		}
	}

	// [EN] Terminate entity list with ENTITYNUM_NONE sentinel. / [RU] Завершить список сущностей маркером ENTITYNUM_NONE.
	msg.WriteBits( ENTITYNUM_NONE, GENTITYNUM_BITS );

	// [EN] Existing comment translated: write the PVS to the snapshot. / [RU] Перевод комментария: записать PVS в снапшот.
	// write the PVS to the snapshot
// [EN] Optional raw PVS diagnostic mode? / [RU] Включён диагностический режим сырого PVS?
#if ASYNC_WRITE_PVS
	// [EN] Loop over max PVS source area slots. / [RU] Цикл по слотам исходных PVS-областей.
	for ( i = 0; i < idEntity::MAX_PVS_AREAS; i++ ) {
		// [EN] Slot contains real source area? / [RU] В слоте реальная исходная область?
		if ( i < numSourceAreas ) {
			// [EN] Write source area index. / [RU] Записать индекс исходной области.
			msg.WriteLong( sourceAreas[ i ] );
		// [EN] Padding area slot. / [RU] Пустой слот области.
		} else {
			// [EN] Write zero padding area. / [RU] Записать нулевую область.
			msg.WriteLong( 0 );
		}
	}
	// [EN] Also write full raw PVS bits for diagnostics. / [RU] Также записать полные сырые биты PVS для диагностики.
	gameLocal.pvs.WritePVS( pvsHandle, msg );
// [EN] End ASYNC_WRITE_PVS block. / [RU] Конец блока ASYNC_WRITE_PVS.
#endif
	// [EN] Loop over all PVS bit words. / [RU] Цикл по всем словам PVS-битов.
	for ( i = 0; i < ENTITY_PVS_SIZE; i++ ) {
		// [EN] Delta-write PVS word vs client's last applied PVS. / [RU] Записать дельтой слово PVS относительно прошлого PVS клиента.
		msg.WriteDeltaLong( clientPVS[clientNum][i], snapshot->pvs[i] );
	}

	// [EN] Existing comment translated: free the PVS handle. / [RU] Перевод комментария: освободить PVS-дескриптор.
	// free the PVS
	// [EN] Release current PVS handle. / [RU] Освободить текущий PVS-дескриптор.
	pvs.FreeCurrentPVS( pvsHandle );

	// [EN] Existing comment translated: write the game and player state to the snapshot. / [RU] Перевод комментария: записать состояние игры и игрока в снапшот.
	// write the game and player state to the snapshot
	// [EN] ENTITYNUM_NONE holds game/player state baseline; existing inline comment translated: ENTITYNUM_NONE is used for game and player state. / [RU] ENTITYNUM_NONE хранит базу состояния игры/игрока; перевод встроенного комментария: ENTITYNUM_NONE используется для состояния игры и игрока.
	base = clientEntityStates[clientNum][ENTITYNUM_NONE];	// ENTITYNUM_NONE is used for the game and player state
	// [EN] Old game/player state baseline exists? / [RU] Старая база состояния игры/игрока есть?
	if ( base ) {
		// [EN] Prepare old baseline for delta reading. / [RU] Подготовить старую базу к чтению дельты.
		base->state.BeginReading();
	}
	// [EN] Allocate new state node for ENTITYNUM_NONE. / [RU] Выделить новый узел состояния для ENTITYNUM_NONE.
	newBase = entityStateAllocator.Alloc();
	// [EN] Mark node as game/player state holder. / [RU] Пометить узел как хранитель состояния игры/игрока.
	newBase->entityNumber = ENTITYNUM_NONE;
	// [EN] Link into snapshot state list. / [RU] Добавить в список состояний снапшота.
	newBase->next = snapshot->firstEntityState;
	// [EN] Update snapshot head. / [RU] Обновить голову списка снапшота.
	snapshot->firstEntityState = newBase;
	// [EN] Init new state buffer. / [RU] Инициализировать буфер нового состояния.
	newBase->state.Init( newBase->stateBuf, sizeof( newBase->stateBuf ) );
	// [EN] Start writing new state bits. / [RU] Начать запись битов нового состояния.
	newBase->state.BeginWriting();
	// [EN] Init delta coder for player/game state. / [RU] Настроить дельта-кодер состояния игрока/игры.
	deltaMsg.Init( base ? &base->state : NULL, &newBase->state, &msg );
	// [EN] Spectating another valid player? / [RU] Наблюдение за другим существующим игроком?
	if ( player->spectating && player->spectator != player->entityNumber && gameLocal.entities[ player->spectator ] && gameLocal.entities[ player->spectator ]->IsType( idPlayer::Type ) ) {
		// [EN] Serialize spectated player's state instead of spectator's. / [RU] Сериализовать состояние наблюдаемого игрока вместо наблюдателя.
		static_cast< idPlayer * >( gameLocal.entities[ player->spectator ] )->WritePlayerStateToSnapshot( deltaMsg );
	// [EN] Not spectating another player. / [RU] Нет наблюдения за другим игроком.
	} else {
		// [EN] Serialize local player's own state. / [RU] Сериализовать состояние самого игрока.
		player->WritePlayerStateToSnapshot( deltaMsg );
	}
	// [EN] Serialize global/multiplayer game state into same delta. / [RU] Сериализовать глобальное/мультиплеерное состояние в ту же дельту.
	WriteGameStateToSnapshot( deltaMsg );

	// [EN] Existing comment translated: copy the client PVS string for visibility calculation. / [RU] Перевод комментария: скопировать PVS-строку клиентов для расчёта видимости.
	// copy the client PVS string
	// [EN] Copy packed PVS bits covering numPVSClients slots. / [RU] Скопировать упакованные PVS-биты для numPVSClients слотов.
	memcpy( clientInPVS, snapshot->pvs, ( numPVSClients + 7 ) >> 3 );
	// [EN] Reverse byte order inside each int word for network endianness. / [RU] Развернуть порядок байт в каждом int для сетевого порядка.
	LittleRevBytes( clientInPVS, sizeof( int ), sizeof( clientInPVS ) / sizeof ( int ) );
}

/*
================
idGameLocal::ServerApplySnapshot
================
*/
/*
================
[EN] idGameLocal::ServerApplySnapshot: server-side wrapper that applies a
     stored snapshot to a client's active baseline via shared ApplySnapshot
     (used when client acknowledges a snapshot sequence). Keeps server's copy
     of client delta baseline aligned with what client confirmed.
[RU] idGameLocal::ServerApplySnapshot: серверная обёртка, применяющая
     сохранённый снапшот к активной базе клиента через общий ApplySnapshot
     (когда клиент подтвердил sequence). Держит серверную копию дельта-базы
     клиента согласованной с подтверждением.
@param clientNum [EN] Client slot / [RU] Слот клиента
@param sequence [EN] Acknowledged snapshot sequence / [RU] Подтверждённый sequence
@return [EN] true if snapshot was found / [RU] true если снапшот найден
================
*/
bool idGameLocal::ServerApplySnapshot( int clientNum, int sequence ) {
	// [EN] Delegate to shared ApplySnapshot. / [RU] Делегировать общему ApplySnapshot.
	return ApplySnapshot( clientNum, sequence );
}

/*
================
idGameLocal::NetworkEventWarning
================
*/
/*
================
[EN] idGameLocal::NetworkEventWarning: debug warning for malformed/unhandled
     entity network events. Builds text "event %d for entity %d %d: " from
     event id and packed spawnId (entity number and spawn id), appends
     printf-style formatted message and newline to 1024-byte buffer, then
     calls common->DWarning. Helps diagnose desync/missing entities in
     multiplayer logs; does not affect gameplay state.
[RU] idGameLocal::NetworkEventWarning: отладочное предупреждение о
     некорректном/необработанном сетевом событии. Формирует "event %d for
     entity %d %d: " из id события и упакованного spawnId (номер и spawn id),
     дописывает сообщение формата printf и перевод строки в буфер 1024 байта,
     вызывает common->DWarning. Помогает в логах мультиплеера; состояние игры
     не меняет.
@param event [EN] Event being reported / [RU] Событие для сообщения
@param fmt [EN] printf-style format / [RU] Строка формата printf
@param ... [EN] Format arguments / [RU] Аргументы формата
================
*/
void idGameLocal::NetworkEventWarning( const entityNetEvent_t *event, const char *fmt, ... ) {
	// [EN] Local formatted warning buffer (1024 bytes). / [RU] Локальный буфер предупреждения (1024 байта).
	char buf[1024];
	// [EN] Local current buffer length. / [RU] Локальная текущая длина буфера.
	int length = 0;
	// [EN] Local varargs cursor. / [RU] Локальный курсор varargs.
	va_list argptr;

	// [EN] Low GENTITYNUM_BITS bits of spawnId = entity number. / [RU] Младшие GENTITYNUM_BITS бит spawnId = номер сущности.
	int entityNum	= event->spawnId & ( ( 1 << GENTITYNUM_BITS ) - 1 );
	// [EN] High bits of spawnId = spawn id counter. / [RU] Старшие биты spawnId = счётчик спавнов.
	int id			= event->spawnId >> GENTITYNUM_BITS;

	// [EN] Append event id, entity number and spawn id prefix. / [RU] Дописать id события, номер сущности и spawn id в префикс.
	length += idStr::snPrintf( buf+length, sizeof(buf)-1-length, "event %d for entity %d %d: ", event->event, entityNum, id );
	// [EN] Begin reading variadic arguments after fmt. / [RU] Начать чтение varargs после fmt.
	va_start( argptr, fmt );
	// [EN] Append formatted detail text into remaining buffer. / [RU] Дописать отформатированный текст в остаток буфера.
	length = idStr::vsnPrintf( buf+length, sizeof(buf)-1-length, fmt, argptr );
	// [EN] End varargs reading. / [RU] Завершить чтение varargs.
	va_end( argptr );
	// [EN] Append newline. / [RU] Дописать перевод строки.
	idStr::Append( buf, sizeof(buf), "\n" );

	// [EN] Emit debug warning to console/log. / [RU] Вывести отладочное предупреждение в консоль/лог.
	common->DWarning( buf );
}

/*
================
idGameLocal::ServerProcessEntityNetworkEventQueue
================
*/
/*
================
[EN] idGameLocal::ServerProcessEntityNetworkEventQueue: processes queued
     client->server entity events whose time has come. Loops while queue has a
     head, stops if head is in the future, resolves target entity by spawnId
     via idEntityPtr, warns if entity vanished, otherwise initializes idBitMsg
     over stored params and calls ent->ServerReceiveEvent(eventId, time, msg);
     unknown event triggers NetworkEventWarning. Always dequeues/frees the
     processed event. Controls server-side execution of networked entity
     events (doors, triggers, scripted actions).
[RU] idGameLocal::ServerProcessEntityNetworkEventQueue: обрабатывает
     очередь клиентских событий сущностей, время которых пришло. Пока голова
     очереди не в будущем, находит сущность по spawnId через idEntityPtr,
     предупреждает при пропаже, иначе готовит idBitMsg из params и вызывает
     ent->ServerReceiveEvent(eventId, time, msg); неизвестное событие даёт
     NetworkEventWarning. Затем всегда извлекает/освобождает событие. Управляет
     серверным выполнением сетевых событий сущностей (двери, триггеры, скрипты).
================
*/
void idGameLocal::ServerProcessEntityNetworkEventQueue( void ) {
	// [EN] Local target entity pointer. / [RU] Локальный указатель целевой сущности.
	idEntity			*ent;
	// [EN] Local event being processed. / [RU] Локальное обрабатываемое событие.
	entityNetEvent_t	*event;
	// [EN] Local bit message over event params. / [RU] Локальное битовое сообщение параметров события.
	idBitMsg			eventMsg;

	// [EN] While queue has a head event. / [RU] Пока в очереди есть событие.
	while ( eventQueue.Start() ) {
		// [EN] Take head event. / [RU] Взять головное событие.
		event = eventQueue.Start();

		// [EN] Head event scheduled for future time? / [RU] Головное событие ещё в будущем?
		if ( event->time > time ) {
			// [EN] Stop until later frame. / [RU] Остановиться до следующего времени.
			break;
		}

		// [EN] Local weak/secure entity pointer resolved by spawn id. / [RU] Локальный указатель сущности по spawn id.
		idEntityPtr< idEntity > entPtr;

		// [EN] Entity with this spawnId still exists? / [RU] Сущность с таким spawnId существует?
		if( !entPtr.SetSpawnId( event->spawnId ) ) {
			// [EN] Warn that target entity vanished/not spawned. / [RU] Предупредить, что сущность исчезла/не заспавнена.
			NetworkEventWarning( event, "Entity does not exist any longer, or has not been spawned yet." );
		// [EN] Entity resolved. / [RU] Сущность найдена.
		} else {
			// [EN] Get raw entity pointer. / [RU] Получить сырой указатель сущности.
			ent = entPtr.GetEntity();
			// [EN] Debug assert entity non-null. / [RU] Отладочная проверка ненулевого указателя.
			assert( ent );

			// [EN] Initialize event message over stored params buffer. / [RU] Инициализировать сообщение буфером параметров.
			eventMsg.Init( event->paramsBuf, sizeof( event->paramsBuf ) );
			// [EN] Set actual payload size. / [RU] Задать реальный размер данных.
			eventMsg.SetSize( event->paramsSize );
			// [EN] Prepare for reading. / [RU] Подготовить к чтению.
			eventMsg.BeginReading();
			// [EN] Dispatch event on server; false means unknown event id. / [RU] Вызвать событие на сервере; false — неизвестный id.
			if ( !ent->ServerReceiveEvent( event->event, event->time, eventMsg ) ) {
				// [EN] Warn about unknown event id. / [RU] Предупредить о неизвестном id события.
				NetworkEventWarning( event, "unknown event" );
			}
		}

		// [EN] Remove processed event from head. / [RU] Извлечь обработанное событие из головы.
		entityNetEvent_t* freedEvent = eventQueue.Dequeue();
		// [EN] Debug assert dequeue returned the same event. / [RU] Проверка, что извлечено то же событие.
		assert( freedEvent == event );
		// [EN] Return event node to allocator. / [RU] Вернуть узел события в аллокатор.
		eventQueue.Free( event );
	}
}

/*
================
idGameLocal::ServerSendChatMessage
================
*/
/*
================
[EN] idGameLocal::ServerSendChatMessage: sends a reliable chat message
     (GAME_RELIABLE_MESSAGE_CHAT + name string + text string) to one client or
     all clients (to==-1). If the message goes to all or the local client, also
     adds the chat line to local multiplayer HUD/chat log. Controls player text
     chat visibility in multiplayer.
[RU] idGameLocal::ServerSendChatMessage: шлёт надёжное сообщение чата
     (GAME_RELIABLE_MESSAGE_CHAT + имя + текст) одному клиенту или всем (to==-1).
     Если сообщение всем или локальному клиенту, добавляет строку в локальный
     чат/HUD мультиплеера. Управляет видимостью текстового чата игроков.
@param to [EN] Target client slot or -1 for all / [RU] Слот получателя или -1 для всех
@param name [EN] Sender display name / [RU] Имя отправителя
@param text [EN] Chat text / [RU] Текст сообщения
================
*/
void idGameLocal::ServerSendChatMessage( int to, const char *name, const char *text ) {
	// [EN] Local reliable message encoder. / [RU] Локальный кодировщик сообщения.
	idBitMsg outMsg;
	// [EN] Local message buffer. / [RU] Локальный буфер сообщения.
	byte msgBuf[ MAX_GAME_MESSAGE_SIZE ];

	// [EN] Init encoder. / [RU] Инициализировать кодировщик.
	outMsg.Init( msgBuf, sizeof( msgBuf ) );
	// [EN] Start writing. / [RU] Начать запись.
	outMsg.BeginWriting();
	// [EN] Message type: chat. / [RU] Тип сообщения: чат.
	outMsg.WriteByte( GAME_RELIABLE_MESSAGE_CHAT );
	// [EN] Write sender name. / [RU] Записать имя отправителя.
	outMsg.WriteString( name );
	// [EN] Write text without size limit and without byte-align padding. / [RU] Записать текст без ограничения длины и без выравнивания.
	outMsg.WriteString( text, -1, false );
	// [EN] Send reliably to target(s). / [RU] Отправить надёжно получателю(ям).
	networkSystem->ServerSendReliableMessage( to, outMsg );

	// [EN] Message also visible locally (broadcast or local client)? / [RU] Сообщение видно и локально (всем или локальному клиенту)?
	if ( to == -1 || to == localClientNum ) {
		// [EN] Add chat line to local multiplayer chat/HUD. / [RU] Добавить строку в локальный чат/HUD мультиплеера.
		mpGame.AddChatLine( "%s^0: %s\n", name, text );
	}
}

/*
================
idGameLocal::ServerProcessReliableMessage
================
*/
/*
================
[EN] idGameLocal::ServerProcessReliableMessage: handles a reliable message
     sent by a client to the server. Reads one-byte message id and dispatches
     chat/team chat (ProcessChatMessage), voice chat (ProcessVoiceChat), kill
     request (WantKilled), weapon drop (DropWeapon), call/cast vote, entity
     network event queuing (OUTOFORDER_DROP), with a disabled menu message
     under #if 0; unknown ids print a warning. Controls server-side response to
     player multiplayer actions (chat, votes, kills, dropped weapons, events).
[RU] idGameLocal::ServerProcessReliableMessage: обрабатывает надёжное
     сообщение клиента серверу. Читает байт id и направляет чат/командный чат
     (ProcessChatMessage), голосовой чат (ProcessVoiceChat), просьбу
     самоубийства (WantKilled), выброс оружия (DropWeapon), голосование,
     постановку события сущности в очередь (OUTOFORDER_DROP); отключённое
     сообщение меню под #if 0; неизвестный id даёт Warning. Управляет реакцией
     сервера на действия игроков (чат, голосования, смерти, оружие, события).
@param clientNum [EN] Sending client slot / [RU] Слот клиента-отправителя
@param msg [EN] Reliable message data / [RU] Данные надёжного сообщения
================
*/
void idGameLocal::ServerProcessReliableMessage( int clientNum, const idBitMsg &msg ) {
	// [EN] Local message id. / [RU] Локальный id сообщения.
	int id;

	// [EN] Read message type byte. / [RU] Прочитать байт типа сообщения.
	id = msg.ReadByte();
	// [EN] Dispatch by message id. / [RU] Ветвление по id сообщения.
	switch( id ) {
		// [EN] Chat message case. / [RU] Случай обычного чата.
		case GAME_RELIABLE_MESSAGE_CHAT:
		// [EN] Team chat case shares handler. / [RU] Командный чат обрабатывается там же.
		case GAME_RELIABLE_MESSAGE_TCHAT: {
			// [EN] Local sender name buffer. / [RU] Локальный буфер имени отправителя.
			char name[128];
			// [EN] Local chat text buffer. / [RU] Локальный буфер текста чата.
			char text[128];

			// [EN] Read sender name. / [RU] Прочитать имя отправителя.
			msg.ReadString( name, sizeof( name ) );
			// [EN] Read chat text. / [RU] Прочитать текст чата.
			msg.ReadString( text, sizeof( text ) );

			// [EN] Let multiplayer game validate/route chat or team chat. / [RU] Мультиплеер проверяет и рассылает чат или командный чат.
			mpGame.ProcessChatMessage( clientNum, id == GAME_RELIABLE_MESSAGE_TCHAT, name, text, NULL );

			// [EN] End chat case. / [RU] Конец случая чата.
			break;
		}
		// [EN] Voice chat message case. / [RU] Случай голосового чата.
		case GAME_RELIABLE_MESSAGE_VCHAT: {
			// [EN] Read voice chat index/command. / [RU] Прочитать индекс голосового чата.
			int index = msg.ReadLong();
			// [EN] Read one-bit team flag. / [RU] Прочитать однобитный флаг команды.
			bool team = msg.ReadBits( 1 ) != 0;
			// [EN] Process voice chat for sender. / [RU] Обработать голосовой чат отправителя.
			mpGame.ProcessVoiceChat( clientNum, team, index );
			// [EN] End voice chat case. / [RU] Конец случая голосового чата.
			break;
		}
		// [EN] Player requests kill/suicide. / [RU] Игрок просит убить/самоубийство.
		case GAME_RELIABLE_MESSAGE_KILL: {
			// [EN] Apply kill request through multiplayer rules. / [RU] Применить запрос через правила мультиплеера.
			mpGame.WantKilled( clientNum );
			// [EN] End kill case. / [RU] Конец случая kill.
			break;
		}
		// [EN] Player requests weapon drop. / [RU] Игрок просит выбросить оружие.
		case GAME_RELIABLE_MESSAGE_DROPWEAPON: {
			// [EN] Perform weapon drop for client. / [RU] Выполнить выброс оружия клиента.
			mpGame.DropWeapon( clientNum );
			// [EN] End drop case. / [RU] Конец случая выброса.
			break;
		}
		// [EN] Player calls a vote. / [RU] Игрок предлагает голосование.
		case GAME_RELIABLE_MESSAGE_CALLVOTE: {
			// [EN] Let multiplayer parse/start vote from message. / [RU] Мультиплеер разбирает и запускает голосование из сообщения.
			mpGame.ServerCallVote( clientNum, msg );
			// [EN] End call vote case. / [RU] Конец случая запуска голосования.
			break;
		}
		// [EN] Player casts a vote. / [RU] Игрок голосует.
		case GAME_RELIABLE_MESSAGE_CASTVOTE: {
			// [EN] Read one-byte yes/no vote. / [RU] Прочитать байт голоса да/нет.
			bool vote = ( msg.ReadByte() != 0 );
			// [EN] Apply client's vote. / [RU] Учесть голос клиента.
			mpGame.CastVote( clientNum, vote );
			// [EN] End cast vote case. / [RU] Конец случая голосования.
			break;
		}
// [EN] Disabled block (#if 0) for optional menu presence tracking. / [RU] Отключённый блок (#if 0) для отслеживания открытого меню.
#if 0
		// [EN] Existing comment translated: uncomment this if you want to track when players are in a menu. / [RU] Перевод комментария: раскомментируйте, если нужно отслеживать нахождение игроков в меню.
		// uncomment this if you want to track when players are in a menu
		// [EN] Disabled menu message case. / [RU] Отключённый случай сообщения меню.
		case GAME_RELIABLE_MESSAGE_MENU: {
			// [EN] Read one-bit menu flag into unused local. / [RU] Прочитать бит флага меню в неиспользуемую переменную.
			bool menuUp = ( msg.ReadBits( 1 ) != 0 );
			// [EN] Would handle menuUp here. / [RU] Здесь обрабатывался бы menuUp.
			break;
		}
// [EN] End disabled menu block. / [RU] Конец отключённого блока меню.
#endif
		// [EN] Client sends a queued entity network event. / [RU] Клиент шлёт сетевое событие сущности.
		case GAME_RELIABLE_MESSAGE_EVENT: {
			// [EN] Local allocated event pointer. / [RU] Локальный указатель нового события.
			entityNetEvent_t *event;

			// [EN] Existing comment translated: allocate new event. / [RU] Перевод комментария: выделить новое событие.
			// allocate new event
			// [EN] Take event node from event queue allocator. / [RU] Взять узел из аллокатора очереди событий.
			event = eventQueue.Alloc();
			// [EN] Append to queue; OUTOFORDER_DROP removes older out-of-order events later. / [RU] Добавить в очередь; OUTOFORDER_DROP отбросит более старые события.
			eventQueue.Enqueue( event, idEventQueue::OUTOFORDER_DROP );

			// [EN] Read 32-bit entity spawn id. / [RU] Прочитать 32-битный spawn id сущности.
			event->spawnId = msg.ReadBits( 32 );
			// [EN] Read event id byte. / [RU] Прочитать байт id события.
			event->event = msg.ReadByte();
			// [EN] Read event timestamp long. / [RU] Прочитать long времени события.
			event->time = msg.ReadLong();

			// [EN] Read parameter byte count. / [RU] Прочитать число байт параметров.
			event->paramsSize = msg.ReadBits( idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
			// [EN] Event has parameters? / [RU] Есть параметры?
			if ( event->paramsSize ) {
				// [EN] Parameter size exceeds protocol maximum? / [RU] Размер параметров больше максимума протокола?
				if ( event->paramsSize > MAX_EVENT_PARAM_SIZE ) {
					// [EN] Warn invalid param size. / [RU] Предупредить о неверном размере параметров.
					NetworkEventWarning( event, "invalid param size" );
					// [EN] Abort processing this reliable message. / [RU] Прервать обработку сообщения.
					return;
				}
				// [EN] Align to byte boundary before raw data read. / [RU] Выровнять позицию по байту перед чтением данных.
				msg.ReadByteAlign();
				// [EN] Copy parameter payload into event buffer. / [RU] Скопировать данные параметров в буфер события.
				msg.ReadData( event->paramsBuf, event->paramsSize );
			}
			// [EN] End event case. / [RU] Конец случая события.
			break;
		}
		// [EN] Unknown message id default branch. / [RU] Ветка неизвестного id.
		default: {
			// [EN] Log unknown client->server reliable message. / [RU] Записать неизвестное сообщение клиент->сервер.
			Warning( "Unknown client->server reliable message: %d", id );
			// [EN] End default branch. / [RU] Конец ветки default.
			break;
		}
	}
}

/*
================
idGameLocal::ClientShowSnapshot
================
*/
/*
================
[EN] idGameLocal::ClientShowSnapshot: optional debug overlay of entities in
     the current snapshot (cvar net_clientShowSnapshot mode 1..3). Computes
     player view axis and bounds expanded by net_clientShowSnapshotRadius,
     then for entities on snapshotEntities list filters by mode (only changed,
     only with baseline) and intersection with view bounds, draws green debug
     bounds and text with entity number/name and bit sizes written. Purely
     diagnostic visualization, does not affect gameplay/replication.
[RU] idGameLocal::ClientShowSnapshot: отладочный оверлей сущностей текущего
     снапшота (режим cvar net_clientShowSnapshot 1..3). Считает ось взгляда и
     границы игрока, расширенные net_clientShowSnapshotRadius, затем по списку
     snapshotEntities фильтрует по режиму (только изменённые, только с базой)
     и пересечению с границами вида, рисует зелёные отладочные рамки и текст с
     номером/именем и числом записанных бит. Чисто диагностика, на игру не влияет.
@param clientNum [EN] Local client slot / [RU] Слот локального клиента
================
*/
void idGameLocal::ClientShowSnapshot( int clientNum ) const {
	// [EN] Local bit count of entity baseline state. / [RU] Локальное число бит базового состояния.
	int baseBits;
	// [EN] Local entity iterator. / [RU] Локальный итератор сущностей.
	idEntity *ent;
	// [EN] Local client player pointer. / [RU] Локальный указатель игрока клиента.
	idPlayer *player;
	// [EN] Local view orientation matrix. / [RU] Локальная матрица ориентации взгляда.
	idMat3 viewAxis;
	// [EN] Local view visibility bounds. / [RU] Локальные границы области вида.
	idBounds viewBounds;
	// [EN] Local pointer to entity baseline state. / [RU] Локальный указатель базового состояния сущности.
	entityState_t *base;

	// [EN] Debug visualization disabled (mode 0)? / [RU] Визуализация выключена (режим 0)?
	if ( !net_clientShowSnapshot.GetInteger() ) {
		// [EN] Nothing to draw. / [RU] Рисовать нечего.
		return;
	}

	// [EN] Get local player entity. / [RU] Получить сущность локального игрока.
	player = static_cast<idPlayer *>( entities[clientNum] );
	// [EN] No player? / [RU] Игрока нет?
	if ( !player ) {
		// [EN] Return without drawing. / [RU] Выйти без отрисовки.
		return;
	}

	// [EN] Convert player view angles into orientation matrix. / [RU] Преобразовать углы взгляда игрока в матрицу.
	viewAxis = player->viewAngles.ToMat3();
	// [EN] Player physics bounds expanded by debug radius cvar. / [RU] Границы физики игрока, расширенные радиусом из cvar.
	viewBounds = player->GetPhysics()->GetAbsBounds().Expand( net_clientShowSnapshotRadius.GetFloat() );

	// [EN] Walk entities present in snapshot. / [RU] Обойти сущности из снапшота.
	for( ent = snapshotEntities.Next(); ent != NULL; ent = ent->snapshotNode.Next() ) {

		// [EN] Mode 1 shows only entities with nonzero snapshot bits (changed). / [RU] Режим 1 показывает только сущности с ненулевыми битами (изменённые).
		if ( net_clientShowSnapshot.GetInteger() == 1 && ent->snapshotBits == 0 ) {
			// [EN] Skip unchanged entity. / [RU] Пропустить неизменившуюся.
			continue;
		}

		// [EN] Reference entity absolute physics bounds. / [RU] Ссылка на абсолютные границы физики сущности.
		const idBounds &entBounds = ent->GetPhysics()->GetAbsBounds();

		// [EN] Entity outside view bounds? / [RU] Сущность вне области вида?
		if ( !entBounds.IntersectsBounds( viewBounds ) ) {
			// [EN] Skip out-of-view entity. / [RU] Пропустить сущность вне вида.
			continue;
		}

		// [EN] Find baseline entity state for this entity. / [RU] Найти базовое состояние этой сущности.
		base = clientEntityStates[clientNum][ent->entityNumber];
		// [EN] Baseline exists? / [RU] База есть?
		if ( base ) {
			// [EN] Use its written bit count. / [RU] Использовать число записанных бит базы.
			baseBits = base->state.GetNumBitsWritten();
		// [EN] No baseline state. / [RU] Базового состояния нет.
		} else {
			// [EN] Zero bits as default. / [RU] Ноль бит по умолчанию.
			baseBits = 0;
		}

		// [EN] Mode 2 shows only entities having a baseline state. / [RU] Режим 2 показывает только сущности с базовым состоянием.
		if ( net_clientShowSnapshot.GetInteger() == 2 && baseBits == 0 ) {
			// [EN] Skip without baseline. / [RU] Пропустить без базы.
			continue;
		}

		// [EN] Draw green debug box around entity bounds. / [RU] Нарисовать зелёную отладочную рамку вокруг границ.
		gameRenderWorld->DebugBounds( colorGreen, entBounds );
		// [EN] Draw entity number/name and current/baseline byte+bit sizes as world text. / [RU] Нарисовать номер/имя сущности и размеры текущих/базовых байт+бит текстом в мире.
		gameRenderWorld->DrawText( va( "%d: %s (%d,%d bytes of %d,%d)\n", ent->entityNumber,
						// [EN] Continuation: name, current bits (bytes,bits), baseline bits (bytes,bits). / [RU] Продолжение: имя, текущие биты (байты,биты), биты базы (байты,биты).
						ent->name.c_str(), ent->snapshotBits >> 3, ent->snapshotBits & 7, baseBits >> 3, baseBits & 7 ),
							// [EN] Text position/scale/color/axis/alignment arguments. / [RU] Позиция/масштаб/цвет/ось/выравнивание текста.
							entBounds.GetCenter(), 0.1f, colorWhite, viewAxis, 1 );
	}
}

/*
================
idGameLocal::UpdateLagometer
================
*/
/*
================
[EN] idGameLocal::UpdateLagometer: scrolls the RGBA lagometer image one
     column left, clears the new rightmost column, then draws vertical bars:
     green above the middle for how far prediction is ahead of server (scaled
     /16), red below for server ahead / extrapolation (capped 10), and a bottom
     indicator for duplicated usercmds (red, green if <=2). Visualizes network
     prediction/lag graph in multiplayer HUD; purely diagnostic.
[RU] idGameLocal::UpdateLagometer: сдвигает RGBA-картинку лагометра на столбец
     влево, очищает новый правый столбец и рисует полосы: зелёную выше центра
     для опережения предсказания над сервером (/16), красную ниже для
     отставания/экстраполяции (до 10), и индикатор дублированных usercmd внизу
     (красный, зелёный при <=2). График задержки/предсказания в HUD мультиплеера;
     чисто диагностика.
@param aheadOfServer [EN] Prediction lead in milliseconds / [RU] Опережение предсказания в мс
@param dupeUsercmds [EN] Number of duplicated usercmds / [RU] Число дублированных usercmds
================
*/
void idGameLocal::UpdateLagometer( int aheadOfServer, int dupeUsercmds ) {
		// [EN] Local row/column indices and scaled lead. / [RU] Локальные индексы строк/столбцов и масштабированное опережение.
		int i, j, ahead;
		// [EN] Shift every pixel row one pixel left by copying its raw RGBA bytes. / [RU] Сдвинуть строки пикселей на один пиксель влево копированием RGBA-байт.
		for ( i = 0; i < LAGO_HEIGHT; i++ ) {
			// [EN] memmove row i by 4 bytes (one pixel), preserving remaining width-1 pixels. / [RU] Сдвинуть строку i на 4 байта (пиксель), сохранив width-1 пикселей.
			memmove( (byte *)lagometer + LAGO_WIDTH * 4 * i, (byte *)lagometer + LAGO_WIDTH * 4 * i + 4, ( LAGO_WIDTH - 1 ) * 4 );
		}
		// [EN] New rightmost column index. / [RU] Индекс нового правого столбца.
		j = LAGO_WIDTH - 1;
		// [EN] Clear the new rightmost column in all rows. / [RU] Очистить новый правый столбец во всех строках.
		for ( i = 0; i < LAGO_HEIGHT; i++ ) {
			// [EN] Set RGBA of lagometer[i][j] to zero. / [RU] Обнулить RGBA ячейки lagometer[i][j].
			lagometer[i][j][0] = lagometer[i][j][1] = lagometer[i][j][2] = lagometer[i][j][3] = 0;
		}
		// [EN] Convert lead in ms to pixel rows (16 ms per row), rounded. / [RU] Перевести опережение мс в строки пикселей (16 мс на строку) с округлением.
		ahead = idMath::Rint( (float)aheadOfServer / 16.0f );
		// [EN] Ahead or exactly on time? / [RU] Опережение или точно вовремя?
		if ( ahead >= 0 ) {
			// [EN] Draw green bar upward from center row 5, capped at 5 rows. / [RU] Рисовать зелёную полосу вверх от центральной строки 5, максимум 5 строк.
			for ( i = 2 * Max( 0, 5 - ahead ); i < 2 * 5; i++ ) {
				// [EN] Green channel = 255. / [RU] Зелёный канал = 255.
				lagometer[i][j][1] = 255;
				// [EN] Alpha channel = 255. / [RU] Альфа-канал = 255.
				lagometer[i][j][3] = 255;
			}
		// [EN] Behind server / negative lead. / [RU] Отставание от сервера / отрицательное опережение.
		} else {
			// [EN] Draw red/yellow bar downward from center, capped at 10 rows. / [RU] Рисовать красно-жёлтую полосу вниз от центра, максимум 10 строк.
			for ( i = 2 * 5; i < 2 * ( 5 + Min( 10, -ahead ) ); i++ ) {
				// [EN] Red channel = 255. / [RU] Красный канал = 255.
				lagometer[i][j][0] = 255;
				// [EN] Green channel = 255 (yellow). / [RU] Зелёный канал = 255 (жёлтый).
				lagometer[i][j][1] = 255;
				// [EN] Alpha channel = 255. / [RU] Альфа-канал = 255.
				lagometer[i][j][3] = 255;
			}
		}
		// [EN] Draw bottom indicator for up to 6 pairs of duplicate usercmd rows. / [RU] Нарисовать нижний индикатор до 6 пар строк дублированных usercmd.
		for ( i = LAGO_HEIGHT - 2 * Min( 6, dupeUsercmds ); i < LAGO_HEIGHT; i++ ) {
			// [EN] Red channel always 255 for duplicate indicator. / [RU] Красный канал всегда 255 для индикатора дублей.
			lagometer[i][j][0] = 255;
			// [EN] Few duplicates (<=2)? / [RU] Мало дублей (<=2)?
			if ( dupeUsercmds <= 2 ) {
				// [EN] Green channel = 255 turns indicator yellow instead of red. / [RU] Зелёный = 255 делает индикатор жёлтым вместо красного.
				lagometer[i][j][1] = 255;
			}
			// [EN] Alpha channel = 255 for indicator. / [RU] Альфа-канал = 255 для индикатора.
			lagometer[i][j][3] = 255;
		}
}

/*
================
idGameLocal::ClientReadSnapshot
================
*/
/*
================
[EN] idGameLocal::ClientReadSnapshot: receives and applies one snapshot on
     the client. Optionally updates/uploads lagometer image, initializes local
     client, clears old debug geometry, updates game time/frame, clears
     snapshotEntities list and allocates snapshot record. Reads entity blocks:
     for each entity number reads delta vs baseline, decodes spawnId/typeNum/
     entityDefNumber via ClientRemapDecl, resolves class type, spawns or
     recreates entity if missing/wrong type/spawnId, adds entity to
     snapshotEntities, calls ent->ReadFromSnapshot and records snapshotBits.
     Then handles local self-smoothing, computes PVS for player/spectated,
     reads PVS delta (and diagnostic raw PVS), adds unchanged entities from
     client PVS, verifies their type and re-reads class data from baseline,
     frees PVS, reads game/player state (handling spectated weapon bounds
     fix), calls ClientShowSnapshot and processes client entity events.
[RU] idGameLocal::ClientReadSnapshot: принимает и применяет снапшот на клиенте.
     При необходимости обновляет/загружает лагометр, включает локальный режим
     клиента, очищает старую отладочную геометрию, обновляет время/кадр, чистит
     snapshotEntities и выделяет запись снапшота. Читает блоки сущностей: для
     каждого номера читает дельту относительно базы, декодирует spawnId/typeNum/
     entityDefNumber через ClientRemapDecl, находит тип, спавнит/пересоздаёт
     сущность при несовпадении, добавляет в snapshotEntities, вызывает
     ent->ReadFromSnapshot и запоминает snapshotBits. Затем self-smoothing,
     PVS для игрока/наблюдаемого, чтение дельты PVS (и сырого PVS), добавление
     неизменившихся сущностей из PVS клиента, проверка типа и чтение данных из
     базы, освобождение PVS, чтение состояния игры/игрока (с правкой границ
     оружия наблюдаемого), ClientShowSnapshot и обработка событий.
@param clientNum [EN] Local client slot / [RU] Слот локального клиента
@param sequence [EN] Snapshot sequence number / [RU] Номер последовательности
@param gameFrame [EN] Snapshot game frame / [RU] Игровой кадр снапшота
@param gameTime [EN] Snapshot game time ms / [RU] Игровое время снапшота, мс
@param dupeUsercmds [EN] Duplicated usercmd count / [RU] Число дублированных usercmd
@param aheadOfServer [EN] Prediction lead ms / [RU] Опережение предсказания, мс
@param msg [EN] Snapshot bit message / [RU] Битовое сообщение снапшота
================
*/
void idGameLocal::ClientReadSnapshot( int clientNum, int sequence, const int gameFrame, const int gameTime, const int dupeUsercmds, const int aheadOfServer, const idBitMsg &msg ) {
	// [EN] Locals: loop index, type number, entityDef number, bits read before entity. / [RU] Локальные: индекс, номер типа, номер entityDef, бит до сущности.
	int				i, typeNum, entityDefNumber, numBitsRead;
	// [EN] Local resolved class type info. / [RU] Локальная информация о типе класса.
	idTypeInfo		*typeInfo;
	// [EN] Local entity pointer. / [RU] Локальный указатель сущности.
	idEntity		*ent;
	// [EN] Local player and spectated player pointers. / [RU] Локальные указатели игрока и наблюдаемого.
	idPlayer		*player, *spectated;
	// [EN] Local PVS handle. / [RU] Локальный PVS-дескриптор.
	pvsHandle_t		pvsHandle;
	// [EN] Local args dictionary for spawning entity. / [RU] Локальный словарь аргументов спавна.
	idDict			args;
	// [EN] Local classname pointer from entityDef. / [RU] Локальный указатель имени класса из entityDef.
	const char		*classname;
	// [EN] Local delta reader for snapshot fields. / [RU] Локальный дельта-читатель полей снапшота.
	idBitMsgDelta	deltaMsg;
	// [EN] Local allocated snapshot record. / [RU] Локальная запись снапшота.
	snapshot_t		*snapshot;
	// [EN] Local old/new entity baseline pointers. / [RU] Локальные указатели старой/новой базы.
	entityState_t	*base, *newBase;
	// [EN] Local decoded entity spawn id. / [RU] Локальный декодированный spawn id.
	int				spawnId;
	// [EN] Local PVS source areas count and array. / [RU] Локальные число и массив исходных PVS-областей.
	int				numSourceAreas, sourceAreas[ idEntity::MAX_PVS_AREAS ];
	// [EN] Local weapon pointer for spectated player bounds fix. / [RU] Локальный указатель оружия для правки границ наблюдаемого.
	idWeapon		*weap;

	// [EN] Lagometer enabled and renderer exists? / [RU] Лагометр включён и рендерер есть?
	if ( net_clientLagOMeter.GetBool() && renderSystem ) {
		// [EN] Advance lagometer with current lead/duplicates. / [RU] Продвинуть лагометр с текущим опережением/дублями.
		UpdateLagometer( aheadOfServer, dupeUsercmds );
		// [EN] Upload updated pixels to lagometer texture; failure disables cvar. / [RU] Загрузить пиксели в текстуру; при сбое выключить cvar.
		if ( !renderSystem->UploadImage( LAGO_IMAGE, (byte *)lagometer, LAGO_IMG_WIDTH, LAGO_IMG_HEIGHT ) ) {
			// [EN] Log upload failure. / [RU] Записать сбой загрузки.
			common->Printf( "lagometer: UploadImage failed. turning off net_clientLagOMeter\n" );
			// [EN] Disable lagometer cvar. / [RU] Выключить cvar лагометра.
			net_clientLagOMeter.SetBool( false );
		}
	}

	// [EN] Switch gameLocal to client mode for this slot. / [RU] Переключить gameLocal в клиентский режим слота.
	InitLocalClient( clientNum );

	// [EN] Existing comment translated: clear any debug lines from a previous frame. / [RU] Перевод комментария: очистить отладочные линии прошлого кадра.
	// clear any debug lines from a previous frame
	// [EN] Clear debug lines in render world at current time. / [RU] Очистить отладочные линии мира рендера.
	gameRenderWorld->DebugClearLines( time );

	// [EN] Existing comment translated: clear any debug polygons from a previous frame. / [RU] Перевод комментария: очистить отладочные полигоны прошлого кадра.
	// clear any debug polygons from a previous frame
	// [EN] Clear debug polygons. / [RU] Очистить отладочные полигоны.
	gameRenderWorld->DebugClearPolygons( time );

	// [EN] Existing comment translated: update the game time. / [RU] Перевод комментария: обновить игровое время.
	// update the game time
	// [EN] Set game frame number from snapshot. / [RU] Задать номер кадра из снапшота.
	framenum = gameFrame;
	// [EN] Set game time from snapshot. / [RU] Задать игровое время из снапшота.
	time = gameTime;
	// [EN] Previous frame time = current - frame duration. / [RU] Время прошлого кадра = текущее - длительность кадра.
	previousTime = time - msec;

	// [EN] Existing comment translated: so that StartSound/StopSound doesn't risk skipping. / [RU] Перевод комментария: чтобы StartSound/StopSound не пропускали звуки.
	// so that StartSound/StopSound doesn't risk skipping
	// [EN] Mark new frame for sound/event logic. / [RU] Отметить новый кадр для звука/событий.
	isNewFrame = true;

	// [EN] Existing comment translated: clear the snapshot entity list. / [RU] Перевод комментария: очистить список сущностей снапшота.
	// clear the snapshot entity list
	// [EN] Remove all entities from previous snapshot list. / [RU] Убрать сущности прошлого снапшота.
	snapshotEntities.Clear();

	// [EN] Existing comment translated: allocate new snapshot. / [RU] Перевод комментария: выделить новый снапшот.
	// allocate new snapshot
	// [EN] Allocate snapshot record. / [RU] Выделить запись снапшота.
	snapshot = snapshotAllocator.Alloc();
	// [EN] Store sequence. / [RU] Сохранить sequence.
	snapshot->sequence = sequence;
	// [EN] Empty entity state list. / [RU] Пустой список состояний.
	snapshot->firstEntityState = NULL;
	// [EN] Link at client snapshot list head. / [RU] Добавить в голову списка клиента.
	snapshot->next = clientSnapshots[clientNum];
	// [EN] Update head pointer. / [RU] Обновить голову списка.
	clientSnapshots[clientNum] = snapshot;

// [EN] Protocol tags enabled: read seed first. / [RU] Метки включены: сначала прочитать seed.
#if ASYNC_WRITE_TAGS
	// [EN] Local tag random generator. / [RU] Локальный генератор меток.
	idRandom tagRandom;
	// [EN] Seed generator from message long. / [RU] Засеять генератор long из сообщения.
	tagRandom.SetSeed( msg.ReadLong() );
// [EN] End ASYNC_WRITE_TAGS block in snapshot reader. / [RU] Конец блока ASYNC_WRITE_TAGS в чтении снапшота.
#endif

	// [EN] Existing comment translated: read all entities from the snapshot. / [RU] Перевод комментария: прочитать все сущности снапшота.
	// read all entities from the snapshot
	// [EN] Read first entity number, loop until ENTITYNUM_NONE sentinel. / [RU] Читать номера сущностей до маркера ENTITYNUM_NONE.
	for ( i = msg.ReadBits( GENTITYNUM_BITS ); i != ENTITYNUM_NONE; i = msg.ReadBits( GENTITYNUM_BITS ) ) {

		// [EN] Get old baseline state for entity i. / [RU] Получить старую базу сущности i.
		base = clientEntityStates[clientNum][i];
		// [EN] Old baseline exists? / [RU] Старая база есть?
		if ( base ) {
			// [EN] Prepare baseline for delta read. / [RU] Подготовить базу к чтению дельты.
			base->state.BeginReading();
		}
		// [EN] Allocate new baseline state node. / [RU] Выделить новый узел базового состояния.
		newBase = entityStateAllocator.Alloc();
		// [EN] Set entity number. / [RU] Задать номер сущности.
		newBase->entityNumber = i;
		// [EN] Push into snapshot entity state list. / [RU] Добавить в список состояний снапшота.
		newBase->next = snapshot->firstEntityState;
		// [EN] Update snapshot head. / [RU] Обновить голову списка снапшота.
		snapshot->firstEntityState = newBase;
		// [EN] Init new state buffer. / [RU] Инициализировать буфер нового состояния.
		newBase->state.Init( newBase->stateBuf, sizeof( newBase->stateBuf ) );
		// [EN] Begin writing decoded new baseline. / [RU] Начать запись декодированной базы.
		newBase->state.BeginWriting();

		// [EN] Remember bit position before entity for snapshotBits metric. / [RU] Запомнить битовую позицию до сущности для метрики snapshotBits.
		numBitsRead = msg.GetNumBitsRead();

		// [EN] Init delta coder: old baseline -> new baseline, source message. / [RU] Настроить дельта-кодер: старая база -> новая база, сообщение.
		deltaMsg.Init( base ? &base->state : NULL, &newBase->state, &msg );

		// [EN] Decode lower spawnId bits. / [RU] Декодировать младшие биты spawnId.
		spawnId = deltaMsg.ReadBits( 32 - GENTITYNUM_BITS );
		// [EN] Decode entity class type number. / [RU] Декодировать номер типа класса.
		typeNum = deltaMsg.ReadBits( idClass::GetTypeNumBits() );
		// [EN] Decode entityDef number and remap via client decl remap. / [RU] Декодировать номер entityDef и переназначить через client remap.
		entityDefNumber = ClientRemapDecl( DECL_ENTITYDEF, deltaMsg.ReadBits( entityDefBits ) );

		// [EN] Resolve runtime class type by type number. / [RU] Найти тип класса по номеру.
		typeInfo = idClass::GetType( typeNum );
		// [EN] Unknown type number? / [RU] Неизвестный номер типа?
		if ( !typeInfo ) {
			// [EN] Fatal error for unknown entity class. / [RU] Фатальная ошибка неизвестного класса сущности.
			Error( "Unknown type number %d for entity %d with class number %d", typeNum, i, entityDefNumber );
		}

		// [EN] Existing entity in slot i (may be NULL). / [RU] Сущность в слоте i (может быть NULL).
		ent = entities[i];

		// [EN] Existing comment translated: if there is no entity or an entity of the wrong type. / [RU] Перевод комментария: если сущности нет или тип/spawnId/entityDef не совпадает.
		// if there is no entity or an entity of the wrong type
		// [EN] Recreate entity if missing or mismatched class/entityDef/spawnId. / [RU] Пересоздать сущность при отсутствии или несовпадении класса/entityDef/spawnId.
		if ( !ent || ent->GetType()->typeNum != typeNum || ent->entityDefNumber != entityDefNumber || spawnId != spawnIds[ i ] ) {

			// [EN] Client slot entity already exists and is being recycled? / [RU] Сущность клиентского слота уже есть и пересоздаётся?
			if ( i < MAX_CLIENTS && ent ) {
				// [EN] Existing comment translated: SPAWN_PLAYER should take care of spawning the entity with the right spawnId. / [RU] Перевод комментария: SPAWN_PLAYER должен был создать сущность с нужным spawnId.
				// SPAWN_PLAYER should be taking care of spawning the entity with the right spawnId
				// [EN] Warn about recycling client entity. / [RU] Предупредить о пересоздании сущности клиента.
				common->Warning( "ClientReadSnapshot: recycling client entity %d\n", i );
			}

			// [EN] Delete old/mismatched entity. / [RU] Удалить старую/несовпадающую сущность.
			delete ent;

			// [EN] Set temporary spawnCount used by spawn helpers to decoded spawnId. / [RU] Задать временный spawnCount для спавна из декодированного spawnId.
			spawnCount = spawnId;

			// [EN] Clear spawn args dictionary. / [RU] Очистить словарь аргументов спавна.
			args.Clear();
			// [EN] Tell spawner target entity slot number. / [RU] Указать спавнеру номер слота сущности.
			args.SetInt( "spawn_entnum", i );
			// [EN] Give entity default name entity<N>. / [RU] Задать имя entity<N> по умолчанию.
			args.Set( "name", va( "entity%d", i ) );

			// [EN] entityDef number valid (not NULL decl)? / [RU] Номер entityDef валиден (не NULL-декларация)?
			if ( entityDefNumber >= 0 ) {
				// [EN] Server entityDef index beyond local decl count? / [RU] Индекс entityDef сервера вне локальных деклараций?
				if ( entityDefNumber >= declManager->GetNumDecls( DECL_ENTITYDEF ) ) {
					// [EN] Fatal error: server has different entityDef count. / [RU] Фатальная ошибка: у сервера другое число entityDef.
					Error( "server has %d entityDefs instead of %d", entityDefNumber, declManager->GetNumDecls( DECL_ENTITYDEF ) );
				}
				// [EN] Get classname string from entityDef declaration. / [RU] Получить имя класса из декларации entityDef.
				classname = declManager->DeclByIndex( DECL_ENTITYDEF, entityDefNumber, false )->GetName();
				// [EN] Pass classname to spawn args. / [RU] Передать classname в аргументы спавна.
				args.Set( "classname", classname );
				// [EN] Spawn via entityDef and verify resulting entity/type. / [RU] Заспавнить по entityDef и проверить сущность/тип.
				if ( !SpawnEntityDef( args, &ent ) || !entities[i] || entities[i]->GetType()->typeNum != typeNum ) {
					// [EN] Fatal spawn failure for classname/type. / [RU] Фатальная ошибка спавна класса/типа.
					Error( "Failed to spawn entity with classname '%s' of type '%s'", classname, typeInfo->classname );
				}
			// [EN] No entityDef: spawn directly by class type (map/Dynamic entity). / [RU] Нет entityDef: спавнить напрямую по типу класса.
			} else {
				// [EN] Spawn by type with temporary args. / [RU] Заспавнить по типу с временными аргументами.
				ent = SpawnEntityType( *typeInfo, &args, true );
				// [EN] Verify entity slot now contains correct type. / [RU] Проверить, что в слоте правильный тип.
				if ( !entities[i] || entities[i]->GetType()->typeNum != typeNum ) {
					// [EN] Fatal spawn failure by type. / [RU] Фатальная ошибка спавна по типу.
					Error( "Failed to spawn entity of type '%s'", typeInfo->classname );
				}
			}
			// [EN] Spawned in a client slot beyond current numClients? / [RU] Заспавнена в клиентском слоте выше текущего numClients?
			if ( i < MAX_CLIENTS && i >= numClients ) {
				// [EN] Grow known client count to include this slot. / [RU] Увеличить число известных клиентов до этого слота.
				numClients = i + 1;
			}
		}

		// [EN] Existing comment translated: add the entity to the snapshot list. / [RU] Перевод комментария: добавить сущность в список снапшота.
		// add the entity to the snapshot list
		// [EN] Append entity to snapshotEntities list. / [RU] Добавить сущность в список snapshotEntities.
		ent->snapshotNode.AddToEnd( snapshotEntities );
		// [EN] Mark entity as belonging to this snapshot sequence. / [RU] Отметить сущность как принадлежащую этому sequence.
		ent->snapshotSequence = sequence;

		// read the class specific data from the snapshot
		// [EN] Existing comment translated: read the class specific data from the snapshot. / [RU] Перевод комментария: прочитать из снапшота данные конкретного класса.
		// [EN] Let entity decode its own fields from delta into new baseline. / [RU] Сущность декодирует свои поля из дельты в новую базу.
		ent->ReadFromSnapshot( deltaMsg );

		// [EN] Number of snapshot bits consumed by this entity (diagnostic/overlay). / [RU] Число бит снапшота, потраченных сущностью (диагностика/оверлей).
		ent->snapshotBits = msg.GetNumBitsRead() - numBitsRead;

// [EN] Protocol consistency tags enabled? / [RU] Метки согласованности включены?
#if ASYNC_WRITE_TAGS
		// [EN] Compare received tag with expected random sequence. / [RU] Сравнить полученную метку с ожидаемой случайной последовательностью.
		if ( msg.ReadLong() != tagRandom.RandomInt() ) {
			// [EN] On desync dump current game state to file for debugging. / [RU] При рассинхроне сохранить состояние игры в файл для отладки.
			cmdSystem->BufferCommandText( CMD_EXEC_NOW, "writeGameState" );
			// [EN] Valid entityDef number available? / [RU] Доступен валидный номер entityDef?
			if ( entityDefNumber >= 0 && entityDefNumber < declManager->GetNumDecls( DECL_ENTITYDEF ) ) {
				// [EN] Resolve classname for error message. / [RU] Получить classname для текста ошибки.
				classname = declManager->DeclByIndex( DECL_ENTITYDEF, entityDefNumber, false )->GetName();
				// [EN] Fatal desync error with classname/type. / [RU] Фатальная ошибка рассинхрона с classname/типом.
				Error( "write to and read from snapshot out of sync for classname '%s' of type '%s'", classname, typeInfo->classname );
			// [EN] No valid entityDef. / [RU] Валидного entityDef нет.
			} else {
				// [EN] Fatal desync error with type only. / [RU] Фатальная ошибка рассинхрона только с типом.
				Error( "write to and read from snapshot out of sync for type '%s'", typeInfo->classname );
			}
		}
// [EN] End ASYNC_WRITE_TAGS block. / [RU] Конец блока ASYNC_WRITE_TAGS.
#endif
	}

	// [EN] Get local player entity from client slot. / [RU] Получить сущность локального игрока.
	player = static_cast<idPlayer *>( entities[clientNum] );
	// [EN] Player entity missing? / [RU] Сущности игрока нет?
	if ( !player ) {
		// [EN] Abort snapshot processing without player. / [RU] Прервать обработку снапшота без игрока.
		return;
	}

	// [EN] Existing comment translated: if prediction is off, enable local client smoothing. / [RU] Перевод комментария: если предсказание отключено, включить сглаживание локального клиента.
	// if prediction is off, enable local client smoothing
	// [EN] Smooth own position when more than 2 duplicate usercmds were needed. / [RU] Сглаживать свою позицию, когда потребовалось больше 2 дублей usercmd.
	player->SetSelfSmooth( dupeUsercmds > 2 );

	// [EN] Player spectates another existing client? / [RU] Игрок наблюдает другого существующего клиента?
	if ( player->spectating && player->spectator != clientNum && entities[ player->spectator ] ) {
		// [EN] Use spectated player as PVS source. / [RU] Использовать наблюдаемого как источник PVS.
		spectated = static_cast< idPlayer * >( entities[ player->spectator ] );
	// [EN] Otherwise own player. / [RU] Иначе сам игрок.
	} else {
		// [EN] PVS source is local player. / [RU] Источник PVS — локальный игрок.
		spectated = player;
	}

	// [EN] Existing comment translated: get PVS for this player. / [RU] Перевод комментария: получить PVS для игрока.
	// get PVS for this player
	// [EN] Existing comment translated: don't use PVSAreas for networking because PVSAreas depends on animations (and md5 bounds), which are not synchronized. / [RU] Перевод комментария: не использовать PVSAreas в сети, так как они зависят от анимаций/границ, не синхронизированных.
	// don't use PVSAreas for networking - PVSAreas depends on animations (and md5 bounds), which are not synchronized
	// [EN] Compute source PVS areas from spectated player's physics bounds. / [RU] Вычислить исходные PVS-области по границам наблюдаемого.
	numSourceAreas = gameRenderWorld->BoundsInAreas( spectated->GetPlayerPhysics()->GetAbsBounds(), sourceAreas, idEntity::MAX_PVS_AREAS );
	// [EN] Setup current PVS handle. / [RU] Настроить PVS-дескриптор.
	pvsHandle = gameLocal.pvs.SetupCurrentPVS( sourceAreas, numSourceAreas, PVS_NORMAL );

	// [EN] Existing comment translated: read the PVS from the snapshot. / [RU] Перевод комментария: прочитать PVS из снапшота.
	// read the PVS from the snapshot
// [EN] Optional raw PVS diagnostic block. / [RU] Необязательный диагностический блок сырого PVS.
#if ASYNC_WRITE_PVS
	// [EN] Local array for raw server PVS areas. / [RU] Локальный массив областей PVS сервера.
	int serverPVS[idEntity::MAX_PVS_AREAS];
	// [EN] Start padding index at number of client source areas. / [RU] Начать индекс заполнения с числа областей клиента.
	i = numSourceAreas;
	// [EN] Fill remaining client area slots with zero. / [RU] Заполнить оставшиеся слоты областей нулями.
	while ( i < idEntity::MAX_PVS_AREAS ) {
		// [EN] Zero next source area slot. / [RU] Обнулить следующий слот области.
		sourceAreas[ i++ ] = 0;
	}
	// [EN] Read fixed array of server PVS areas. / [RU] Прочитать фиксированный массив областей PVS сервера.
	for ( i = 0; i < idEntity::MAX_PVS_AREAS; i++ ) {
		// [EN] Read server area index. / [RU] Прочитать индекс области сервера.
		serverPVS[ i ] = msg.ReadLong();
	}
	// [EN] Compare client and server PVS area arrays. / [RU] Сравнить массивы областей клиента и сервера.
	if ( memcmp( sourceAreas, serverPVS, idEntity::MAX_PVS_AREAS * sizeof( int ) ) ) {
		// [EN] Warn mismatch with sequence. / [RU] Предупредить о несовпадении с sequence.
		common->Warning( "client PVS areas != server PVS areas, sequence 0x%x", sequence );
		// [EN] Loop to print client areas. / [RU] Цикл печати областей клиента.
		for ( i = 0; i < idEntity::MAX_PVS_AREAS; i++ ) {
			// [EN] Debug-print client area i. / [RU] Отладочно напечатать область клиента i.
			common->DPrintf( "%3d ", sourceAreas[ i ] );
		}
		// [EN] New line after client areas. / [RU] Перевод строки после областей клиента.
		common->DPrintf( "\n" );
		// [EN] Loop to print server areas. / [RU] Цикл печати областей сервера.
		for ( i = 0; i < idEntity::MAX_PVS_AREAS; i++ ) {
			// [EN] Debug-print server area i. / [RU] Отладочно напечатать область сервера i.
			common->DPrintf( "%3d ", serverPVS[ i ] );
		}
		// [EN] New line after server areas. / [RU] Перевод строки после областей сервера.
		common->DPrintf( "\n" );
	}
	// [EN] Read diagnostic raw PVS bits. / [RU] Прочитать диагностические сырые биты PVS.
	gameLocal.pvs.ReadPVS( pvsHandle, msg );
// [EN] End ASYNC_WRITE_PVS diagnostic block. / [RU] Конец диагностического блока ASYNC_WRITE_PVS.
#endif
	// [EN] Loop over PVS bit words. / [RU] Цикл по словам PVS-битов.
	for ( i = 0; i < ENTITY_PVS_SIZE; i++ ) {
		// [EN] Delta-decode snapshot PVS word from baseline client PVS. / [RU] Декодировать дельтой слово PVS из базового PVS клиента.
		snapshot->pvs[i] = msg.ReadDeltaLong( clientPVS[clientNum][i] );
	}

	// [EN] Existing comment translated: add entities in the PVS that haven't changed since the last applied snapshot. / [RU] Перевод комментария: добавить сущности в PVS, не изменявшиеся с прошлого применённого снапшота.
	// add entities in the PVS that haven't changed since the last applied snapshot
	// [EN] Walk all spawned entities. / [RU] Обойти все заспавненные сущности.
	for( ent = spawnedEntities.Next(); ent != NULL; ent = ent->spawnNode.Next() ) {

		// [EN] Existing comment translated: if the entity is already in the snapshot. / [RU] Перевод комментария: если сущность уже в снапшоте.
		// if the entity is already in the snapshot
		// [EN] Skip entity already updated/read in this sequence. / [RU] Пропустить сущность, уже обработанную в этом sequence.
		if ( ent->snapshotSequence == sequence ) {
			// [EN] Continue to next entity. / [RU] Перейти к следующей сущности.
			continue;
		}

		// [EN] Existing comment translated: if the entity is not in the snapshot PVS. / [RU] Перевод комментария: если сущность не в PVS снапшота.
		// if the entity is not in the snapshot PVS
		// [EN] PVS bit for entity number is clear? / [RU] Бит PVS для номера сущности сброшен?
		if ( !( snapshot->pvs[ent->entityNumber >> 5] & ( 1 << ( ent->entityNumber & 31 ) ) ) ) {
			// [EN] Client locally thinks entity is still in PVS? / [RU] Клиент локально считает сущность всё ещё видимой?
			if ( ent->PhysicsTeamInPVS( pvsHandle ) ) {
				// [EN] Is this a non-client map entity? / [RU] Это картовая сущность не-клиент?
				if ( ent->entityNumber >= MAX_CLIENTS && ent->entityNumber < mapSpawnCount ) {
					// server says it's not in PVS, client says it's in PVS
					// if that happens on map entities, most likely something is wrong
					// I can see that moving pieces along several PVS could be a legit situation though
					// this is a band aid, which means something is not done right elsewhere
					// [EN] Existing comments above translated: server says entity is not in PVS while client says it is; on map entities this likely indicates a bug, moving pieces across PVS can be legitimate but this warning is a band-aid for something not done right elsewhere. / [RU] Перевод комментариев выше: сервер считает сущность вне PVS, а клиент — внутри; для картовых сущностей это вероятная ошибка, движение через PVS бывает законным, но предупреждение — костыль для другой ошибки.
					// [EN] Emit developer warning for stale map entity. / [RU] Выдать предупреждение о устаревшей картовой сущности.
					common->DWarning( "client thinks map entity 0x%x (%s) is stale, sequence 0x%x", ent->entityNumber, ent->name.c_str(), sequence );
				// [EN] Non-map/dynamic entity stale in client PVS? / [RU] Динамическая сущность устарела в PVS клиента?
				} else {
					// [EN] Remove its render model definition. / [RU] Убрать определение модели рендера.
					ent->FreeModelDef();
					// [EN] Refresh visuals after hiding. / [RU] Обновить визуал после скрытия.
					ent->UpdateVisuals();
					// [EN] Unlink its collision clip model from world. / [RU] Отвязать клип-модель столкновений от мира.
					ent->GetPhysics()->UnlinkClip();
				}
			}
			// [EN] Entity outside server PVS, skip adding to snapshot list. / [RU] Сущность вне PVS сервера, не добавлять в список.
			continue;
		}

		// [EN] Existing comment translated: add the entity to the snapshot list. / [RU] Перевод комментария: добавить сущность в список снапшота.
		// add the entity to the snapshot list
		// [EN] Append to snapshotEntities. / [RU] Добавить в snapshotEntities.
		ent->snapshotNode.AddToEnd( snapshotEntities );
		// [EN] Mark entity sequence as present in this snapshot. / [RU] Отметить sequence сущности как присутствующую.
		ent->snapshotSequence = sequence;
		// [EN] Unchanged entity consumed zero snapshot bits. / [RU] Неизменившаяся сущность заняла 0 бит.
		ent->snapshotBits = 0;

		// [EN] Get baseline state for entity. / [RU] Получить базовое состояние сущности.
		base = clientEntityStates[clientNum][ent->entityNumber];
		// [EN] No baseline exists? / [RU] Базы нет?
		if ( !base ) {
			// [EN] Existing comment translated: entity has probably fl.networkSync set to false. / [RU] Перевод комментария: вероятно, у сущности fl.networkSync == false.
			// entity has probably fl.networkSync set to false
			// [EN] Cannot re-read state; leave entity as-is for this snapshot. / [RU] Нельзя перечитать состояние; оставить сущность как есть.
			continue;
		}

		// [EN] Prepare baseline bits for read-back. / [RU] Подготовить биты базы к чтению.
		base->state.BeginReading();

		// [EN] Delta reader with only baseline source, no new state/message. / [RU] Дельта-читатель только из базы, без нового состояния/сообщения.
		deltaMsg.Init( &base->state, NULL, (const idBitMsg *)NULL );

		// [EN] Decode spawnId from stored baseline. / [RU] Декодировать spawnId из базы.
		spawnId = deltaMsg.ReadBits( 32 - GENTITYNUM_BITS );
		// [EN] Decode type number from baseline. / [RU] Декодировать номер типа из базы.
		typeNum = deltaMsg.ReadBits( idClass::GetTypeNumBits() );
		// [EN] Decode entityDef number from baseline. / [RU] Декодировать номер entityDef из базы.
		entityDefNumber = deltaMsg.ReadBits( entityDefBits );

		// [EN] Resolve class type for baseline typeNum. / [RU] Найти тип класса по typeNum базы.
		typeInfo = idClass::GetType( typeNum );

		// [EN] Existing comment translated: if the entity is not the right type. / [RU] Перевод комментария: если тип сущности не совпадает.
		// if the entity is not the right type
		// [EN] Validate type exists and entity type/entityDef matches baseline. / [RU] Проверить тип и совпадение типа/entityDef с базой.
		if ( !typeInfo || ent->GetType()->typeNum != typeNum || ent->entityDefNumber != entityDefNumber ) {
			// should never happen - it does though. with != entityDefNumber only?
			// [EN] Existing inline comment translated: should never happen - it does though, with != entityDefNumber only? Dev warning prints entity name, typeInfo pointer, type numbers and entityDef numbers. / [RU] Перевод встроенного комментария: не должно случаться, но бывает (только при != entityDefNumber?). Предупреждение печатает имя, указатель typeInfo, номера типов и entityDef.
			common->DWarning( "entity '%s' is not the right type %p 0x%d 0x%x 0x%x 0x%x", ent->GetName(), typeInfo, ent->GetType()->typeNum, typeNum, ent->entityDefNumber, entityDefNumber );
			// [EN] Skip mismatched entity. / [RU] Пропустить несовпавшую сущность.
			continue;
		}

		// [EN] Existing comment translated: read the class specific data from the base state. / [RU] Перевод комментария: прочитать данные класса из базового состояния.
		// read the class specific data from the base state
		// [EN] Re-apply baseline fields to the entity. / [RU] Повторно применить поля базы к сущности.
		ent->ReadFromSnapshot( deltaMsg );
	}

	// [EN] Existing comment translated: free the PVS. / [RU] Перевод комментария: освободить PVS.
	// free the PVS
	// [EN] Release PVS handle. / [RU] Освободить PVS-дескриптор.
	pvs.FreeCurrentPVS( pvsHandle );

	// [EN] Existing comment translated: read the game and player state from the snapshot. / [RU] Перевод комментария: прочитать состояние игры и игрока из снапшота.
	// read the game and player state from the snapshot
	// [EN] Baseline ENTITYNUM_NONE stores game/player state; inline comment translation: ENTITYNUM_NONE is used for game and player state. / [RU] База ENTITYNUM_NONE хранит состояние игры/игрока; перевод встроенного комментария: ENTITYNUM_NONE используется для состояния игры и игрока.
	base = clientEntityStates[clientNum][ENTITYNUM_NONE];	// ENTITYNUM_NONE is used for the game and player state
	// [EN] Baseline game/player state exists? / [RU] База состояния игры/игрока есть?
	if ( base ) {
		// [EN] Prepare baseline for delta read. / [RU] Подготовить базу к чтению дельты.
		base->state.BeginReading();
	}
	// [EN] Allocate new state node for ENTITYNUM_NONE. / [RU] Выделить новый узел для ENTITYNUM_NONE.
	newBase = entityStateAllocator.Alloc();
	// [EN] Mark as game/player state holder. / [RU] Пометить как состояние игры/игрока.
	newBase->entityNumber = ENTITYNUM_NONE;
	// [EN] Push into snapshot state list. / [RU] Добавить в список состояний снапшота.
	newBase->next = snapshot->firstEntityState;
	// [EN] Update snapshot state head. / [RU] Обновить голову списка состояний.
	snapshot->firstEntityState = newBase;
	// [EN] Init new state buffer. / [RU] Инициализировать буфер нового состояния.
	newBase->state.Init( newBase->stateBuf, sizeof( newBase->stateBuf ) );
	// [EN] Start writing decoded new state. / [RU] Начать запись декодированного состояния.
	newBase->state.BeginWriting();
	// [EN] Init delta reader for game/player state. / [RU] Настроить дельта-читатель состояния игры/игрока.
	deltaMsg.Init( base ? &base->state : NULL, &newBase->state, &msg );
	// [EN] Spectating another valid player entity? / [RU] Наблюдение за другой сущностью игрока?
	if ( player->spectating && player->spectator != player->entityNumber && gameLocal.entities[ player->spectator ] && gameLocal.entities[ player->spectator ]->IsType( idPlayer::Type ) ) {
		// [EN] Read spectated player's state instead of spectator's. / [RU] Прочитать состояние наблюдаемого вместо наблюдателя.
		static_cast< idPlayer * >( gameLocal.entities[ player->spectator ] )->ReadPlayerStateFromSnapshot( deltaMsg );
		// [EN] Get spectated player's current weapon entity. / [RU] Получить текущее оружие наблюдаемого игрока.
		weap = static_cast< idPlayer * >( gameLocal.entities[ player->spectator ] )->weapon.GetEntity();
		// [EN] Weapon exists and has zero-size render bounds? / [RU] Оружие есть и его render bounds нулевого размера?
		if ( weap && ( weap->GetRenderEntity()->bounds[0] == weap->GetRenderEntity()->bounds[1] ) ) {
			// [EN] Existing comment translated: update the weapon's viewmodel bounds so the model doesn't flicker in the spectator's view. / [RU] Перевод комментария: обновить границы viewmodel оружия, чтобы модель не мерцала у наблюдателя.
			// update the weapon's viewmodel bounds so that the model doesn't flicker in the spectator's view
			// [EN] Ask animator for current bounds at local time. / [RU] Запросить у аниматора текущие границы на локальное время.
			weap->GetAnimator()->GetBounds( gameLocal.time, weap->GetRenderEntity()->bounds );
			// [EN] Refresh weapon visuals with new bounds. / [RU] Обновить визуал оружия с новыми границами.
			weap->UpdateVisuals();
		}
	// [EN] Normal non-spectating player. / [RU] Обычный ненаблюдающий игрок.
	} else {
		// [EN] Read local player's own state. / [RU] Прочитать состояние самого игрока.
		player->ReadPlayerStateFromSnapshot( deltaMsg );
	}
	// [EN] Read global/multiplayer game state. / [RU] Прочитать глобальное/мультиплеерное состояние.
	ReadGameStateFromSnapshot( deltaMsg );

	// [EN] Existing comment translated: visualize the snapshot. / [RU] Перевод комментария: визуализировать снапшот.
	// visualize the snapshot
	// [EN] Run optional snapshot debug overlay. / [RU] Запустить отладочный оверлей снапшота.
	ClientShowSnapshot( clientNum );

	// [EN] Existing comment translated: process entity events. / [RU] Перевод комментария: обработать события сущностей.
	// process entity events
	// [EN] Dispatch queued client entity events whose time arrived. / [RU] Выполнить события сущностей клиента, время которых пришло.
	ClientProcessEntityNetworkEventQueue();
}

/*
================
idGameLocal::ClientApplySnapshot
================
*/
/*
================
[EN] idGameLocal::ClientApplySnapshot: client-side wrapper that moves a
     received snapshot into active baseline via shared ApplySnapshot once the
     client decides to apply that sequence (e.g. after prediction/rollback
     checks). Keeps client delta baseline and PVS aligned with applied state.
[RU] idGameLocal::ClientApplySnapshot: клиентская обёртка, переносящая
     полученный снапшот в активную базу через общий ApplySnapshot, когда клиент
     решает применить этот sequence (после проверок предсказания/отката). Держит
     дельта-базу и PVS клиента согласованными с применённым состоянием.
@param clientNum [EN] Local client slot / [RU] Слот локального клиента
@param sequence [EN] Snapshot sequence to apply / [RU] Sequence для применения
@return [EN] true if snapshot was found and applied / [RU] true если снапшот найден и применён
================
*/
bool idGameLocal::ClientApplySnapshot( int clientNum, int sequence ) {
	// [EN] Delegate to shared ApplySnapshot. / [RU] Делегировать общему ApplySnapshot.
	return ApplySnapshot( clientNum, sequence );
}

/*
================
idGameLocal::ClientProcessEntityNetworkEventQueue
================
*/
/*
================
[EN] idGameLocal::ClientProcessEntityNetworkEventQueue: processes queued
     server->client entity events in time order. Stops when head event time is
     in the future; resolves entity by spawnId, reports warning if target no
     longer exists (but only warns when entity slot is truly empty, otherwise
     silently ignores stale event for replaced entity), else calls
     ent->ClientReceiveEvent(eventId, time, msg); unknown event warns. Dequeues
     and frees event regardless. Controls client-side playback of networked
     entity events (sounds, animations, scripted effects).
[RU] idGameLocal::ClientProcessEntityNetworkEventQueue: обрабатывает очередь
     серверных событий сущностей по времени. Останавливается, если время
     головы в будущем; находит сущность по spawnId, предупреждает при пропаже
     (но только если слот действительно пуст, иначе молча игнорирует устаревшее
     событие заменённой сущности), иначе вызывает
     ent->ClientReceiveEvent(eventId, time, msg); неизвестное событие даёт
     warning. Событие всегда извлекается и освобождается. Управляет клиентским
     воспроизведением сетевых событий (звуки, анимации, эффекты).
================
*/
void idGameLocal::ClientProcessEntityNetworkEventQueue( void ) {
	// [EN] Local target entity pointer. / [RU] Локальный указатель целевой сущности.
	idEntity			*ent;
	// [EN] Local event being processed. / [RU] Локальное обрабатываемое событие.
	entityNetEvent_t	*event;
	// [EN] Local bit message over event params. / [RU] Локальное сообщение параметров события.
	idBitMsg			eventMsg;

	// [EN] While queue contains an event. / [RU] Пока в очереди есть событие.
	while( eventQueue.Start() ) {
		// [EN] Take head event. / [RU] Взять головное событие.
		event = eventQueue.Start();

		// [EN] Existing comment translated: only process forward, in order (stop at future event). / [RU] Перевод комментария: обрабатывать только вперёд, по порядку (остановиться на будущем событии).
		// only process forward, in order
		// [EN] Event time not reached yet? / [RU] Время события ещё не пришло?
		if ( event->time > time ) {
			// [EN] Wait for later frame. / [RU] Ждать следующего кадра.
			break;
		}

		// [EN] Local entity pointer resolved by spawn id. / [RU] Локальный указатель сущности по spawn id.
		idEntityPtr< idEntity > entPtr;

		// [EN] Failed to resolve entity by spawnId? / [RU] Не удалось найти сущность по spawnId?
		if( !entPtr.SetSpawnId( event->spawnId ) ) {
			// [EN] Check whether entity slot is actually empty (new entity not spawned in slot). / [RU] Проверить, действительно ли слот пуст (новая сущность не заняла слот).
			if( !gameLocal.entities[ event->spawnId & ( ( 1 << GENTITYNUM_BITS ) - 1 ) ] ) {
				// [EN] Existing comment translated: if a new entity exists in this position, silently ignore stale event. / [RU] Перевод комментария: если в позиции уже новая сущность, молча игнорировать устаревшее событие.
				// if new entity exists in this position, silently ignore
				// [EN] Warn that target entity vanished/not spawned. / [RU] Предупредить, что сущность исчезла/не заспавнена.
				NetworkEventWarning( event, "Entity does not exist any longer, or has not been spawned yet." );
			}
		// [EN] Entity resolved. / [RU] Сущность найдена.
		} else {
			// [EN] Get raw entity pointer. / [RU] Получить сырой указатель.
			ent = entPtr.GetEntity();
			// [EN] Debug assert entity valid. / [RU] Отладочная проверка сущности.
			assert( ent );

			// [EN] Init event message over stored params. / [RU] Инициализировать сообщение параметрами события.
			eventMsg.Init( event->paramsBuf, sizeof( event->paramsBuf ) );
			// [EN] Set actual payload size. / [RU] Задать реальный размер данных.
			eventMsg.SetSize( event->paramsSize );
			// [EN] Begin reading. / [RU] Начать чтение.
			eventMsg.BeginReading();
			// [EN] Dispatch client-side event; false means unknown event id. / [RU] Вызвать клиентское событие; false — неизвестный id.
			if ( !ent->ClientReceiveEvent( event->event, event->time, eventMsg ) ) {
				// [EN] Warn unknown event id. / [RU] Предупредить о неизвестном id события.
				NetworkEventWarning( event, "unknown event" );
			}
		}

		// [EN] Dequeue processed event. / [RU] Извлечь обработанное событие.
		entityNetEvent_t* freedEvent = eventQueue.Dequeue();
		// [EN] Debug assert same event dequeued. / [RU] Проверка, что извлечено то же событие.
		assert( freedEvent == event );
		// [EN] Return event to allocator. / [RU] Вернуть событие в аллокатор.
		eventQueue.Free( event );
	}
}

/*
================
idGameLocal::ClientProcessReliableMessage
================
*/
/*
================
[EN] idGameLocal::ClientProcessReliableMessage: handles reliable messages sent
     from server to client. Switches on one-byte id: decl remap init/update
     (finds declaration by name and stores local index), spawn/delete player or
     entity, chat/team chat, global sound event/index (with decl remap), menu
     DB message, queued entity event, serverinfo delta dict, map restart,
     tourney line, vote start/update, initial/all portal states, start state,
     warmup time; unknown id is fatal Error. Directly drives multiplayer client
     world/menu/chat/vote/sound synchronization and entity lifecycle.
[RU] idGameLocal::ClientProcessReliableMessage: обрабатывает надёжные
     сообщения сервера клиенту. По байту id: инициализация/обновление remap
     деклараций (поиск по имени, сохранение локального индекса), спавн/удаление
     игрока/сущности, чат/командный чат, глобальный звук (с remap), сообщение БД
     меню, событие сущности в очередь, дельта-словарь serverinfo, рестарт карты,
     tourneyLine, старт/обновление голосования, начальные/все состояния
     порталов, стартовое состояние, время разогрева; неизвестный id — фатальный
     Error. Управляет синхронизацией мира/меню/чата/голосований/звука и
     жизненным циклом сущностей в мультиплеере.
@param clientNum [EN] Local client slot / [RU] Слот локального клиента
@param msg [EN] Reliable message data / [RU] Данные сообщения
================
*/
void idGameLocal::ClientProcessReliableMessage( int clientNum, const idBitMsg &msg ) {
	// [EN] Locals: message id and tourney line value. / [RU] Локальные: id сообщения и значение tourneyLine.
	int			id, line;
	// [EN] Local player pointer for tourney line. / [RU] Локальный указатель игрока для tourneyLine.
	idPlayer	*p;
	// [EN] Local backup/temp serverinfo dictionary. / [RU] Локальный временный словарь serverinfo.
	idDict		backupSI;

	// [EN] Switch into client mode for this slot. / [RU] Переключить в клиентский режим слота.
	InitLocalClient( clientNum );

	// [EN] Read message id byte. / [RU] Прочитать байт id сообщения.
	id = msg.ReadByte();
	// [EN] Dispatch by server message id. / [RU] Ветвление по id сообщения сервера.
	switch( id ) {
		// [EN] Server asks client to rebuild decl remap table. / [RU] Сервер просит клиента перестроить таблицу remap.
		case GAME_RELIABLE_MESSAGE_INIT_DECL_REMAP: {
			// [EN] Initialize client mapping for relevant decl types. / [RU] Инициализировать таблицу клиента для нужных типов.
			InitClientDeclRemap( clientNum );
			// [EN] End init remap case. / [RU] Конец случая init remap.
			break;
		}
		// [EN] Server sends one decl remap entry by name. / [RU] Сервер шлёт одну запись remap по имени.
		case GAME_RELIABLE_MESSAGE_REMAP_DECL: {
			// [EN] Local decl type and server index. / [RU] Локальные тип декларации и индекс сервера.
			int type, index;
			// [EN] Local declaration name buffer. / [RU] Локальный буфер имени декларации.
			char name[MAX_STRING_CHARS];

			// [EN] Read type byte. / [RU] Прочитать байт типа.
			type = msg.ReadByte();
			// [EN] Read server index long. / [RU] Прочитать long индекса сервера.
			index = msg.ReadLong();
			// [EN] Read declaration name string. / [RU] Прочитать строку имени декларации.
			msg.ReadString( name, sizeof( name ) );

			// [EN] Find local declaration of that type/name without loading. / [RU] Найти локальную декларацию типа/имени без загрузки.
			const idDecl *decl = declManager->FindType( (declType_t)type, name, false );
			// [EN] Local declaration found? / [RU] Локальная декларация найдена?
			if ( decl != NULL ) {
				// [EN] Index outside client's remap array? / [RU] Индекс вне массива клиента?
				if ( index >= clientDeclRemap[clientNum][type].Num() ) {
					// [EN] Grow array to fit server index. / [RU] Увеличить массив под индекс сервера.
					clientDeclRemap[clientNum][type].AssureSize( index + 1, -1 );
				}
				// [EN] Store local declaration index at server index slot. / [RU] Сохранить локальный индекс по слоту сервера.
				clientDeclRemap[clientNum][type][index] = decl->Index();
			}
			// [EN] End remap decl case. / [RU] Конец случая remap.
			break;
		}
		// [EN] Server tells client to spawn a player entity. / [RU] Сервер приказывает клиенту заспавнить игрока.
		case GAME_RELIABLE_MESSAGE_SPAWN_PLAYER: {
			// [EN] Read client slot to spawn. / [RU] Прочитать слот клиента для спавна.
			int client = msg.ReadByte();
			// [EN] Read server spawn id long. / [RU] Прочитать long spawn id сервера.
			int spawnId = msg.ReadLong();
			// [EN] No entity yet in client slot? / [RU] В слоте клиента ещё нет сущности?
			if ( !entities[ client ] ) {
				// [EN] Spawn local player entity for that client. / [RU] Заспавнить сущность игрока этого клиента.
				SpawnPlayer( client );
				// [EN] Hide render model until snapshot establishes visuals. / [RU] Скрыть модель рендера до снапшота.
				entities[ client ]->FreeModelDef();
			}
			// fix up the spawnId to match what the server says
			// otherwise there is going to be a bogus delete/new of the client entity in the first ClientReadFromSnapshot
			// [EN] Existing comments above translated: fix up spawnId to match server, otherwise a bogus delete/new of the client entity happens in the first ClientReadSnapshot. / [RU] Перевод комментариев выше: выровнять spawnId под сервер, иначе в первом ClientReadSnapshot сущность клиента ошибочно удалится/пересоздастся.
			// [EN] Store server's spawnId for this client. / [RU] Сохранить spawnId сервера для клиента.
			spawnIds[ client ] = spawnId;
			// [EN] End spawn player case. / [RU] Конец случая спавна игрока.
			break;
		}
		// [EN] Server tells client to delete an entity by spawn id. / [RU] Сервер приказывает удалить сущность по spawn id.
		case GAME_RELIABLE_MESSAGE_DELETE_ENT: {
			// [EN] Read 32-bit packed spawn id. / [RU] Прочитать 32-битный упакованный spawn id.
			int spawnId = msg.ReadBits( 32 );
			// [EN] Local entity pointer resolved by spawn id. / [RU] Локальный указатель сущности по spawn id.
			idEntityPtr< idEntity > entPtr;
			// [EN] Entity not found/already replaced? / [RU] Сущность не найдена/уже заменена?
			if( !entPtr.SetSpawnId( spawnId ) ) {
				// [EN] Ignore delete for unknown/stale entity. / [RU] Игнорировать удаление неизвестной/старой сущности.
				break;
			}
			// [EN] Delete resolved entity. / [RU] Удалить найденную сущность.
			delete entPtr.GetEntity();
			// [EN] End delete entity case. / [RU] Конец случая удаления.
			break;
		}
		// [EN] Chat message from server. / [RU] Сообщение чата от сервера.
		case GAME_RELIABLE_MESSAGE_CHAT:
		// [EN] Team chat shares handler; existing inline comment translated: client should never get a TCHAT though. / [RU] Командный чат обрабатывается так же; перевод встроенного комментария: клиент вообще не должен получать TCHAT.
		case GAME_RELIABLE_MESSAGE_TCHAT: { // (client should never get a TCHAT though)
			// [EN] Local sender name buffer. / [RU] Локальный буфер имени отправителя.
			char name[128];
			// [EN] Local chat text buffer. / [RU] Локальный буфер текста чата.
			char text[128];
			// [EN] Read sender name. / [RU] Прочитать имя отправителя.
			msg.ReadString( name, sizeof( name ) );
			// [EN] Read chat text. / [RU] Прочитать текст чата.
			msg.ReadString( text, sizeof( text ) );
			// [EN] Add chat line to local multiplayer HUD/log. / [RU] Добавить строку в локальный чат/HUD.
			mpGame.AddChatLine( "%s^0: %s\n", name, text );
			// [EN] End chat case. / [RU] Конец случая чата.
			break;
		}
		// [EN] Global sound event by sound event id. / [RU] Глобальный звук по id события.
		case GAME_RELIABLE_MESSAGE_SOUND_EVENT: {
			// [EN] Read one-byte sound event enum. / [RU] Прочитать байт enum звукового события.
			snd_evt_t snd_evt = (snd_evt_t)msg.ReadByte();
			// [EN] Play global sound event on client. / [RU] Проиграть глобальный звук на клиенте.
			mpGame.PlayGlobalSound( -1, snd_evt );
			// [EN] End sound event case. / [RU] Конец случая звукового события.
			break;
		}
		// [EN] Global sound event by remapped sound shader index. / [RU] Глобальный звук по переназначенному индексу шейдера.
		case GAME_RELIABLE_MESSAGE_SOUND_INDEX: {
			// [EN] Read server sound index and translate to local decl index. / [RU] Прочитать индекс сервера и перевести в локальный.
			int index = gameLocal.ClientRemapDecl( DECL_SOUND, msg.ReadLong() );
			// [EN] Valid local sound declaration index? / [RU] Валидный локальный индекс звука?
			if ( index >= 0 && index < declManager->GetNumDecls( DECL_SOUND ) ) {
				// [EN] Resolve sound shader by local index. / [RU] Найти звуковой шейдер по локальному индексу.
				const idSoundShader *shader = declManager->SoundByIndex( index );
				// [EN] Play global sound by shader name. / [RU] Проиграть глобальный звук по имени шейдера.
				mpGame.PlayGlobalSound( -1, SND_COUNT, shader->GetName() );
			}
			// [EN] End sound index case. / [RU] Конец случая звукового индекса.
			break;
		}
		// [EN] Multiplayer message DB event. / [RU] Событие сообщения БД мультиплеера.
		case GAME_RELIABLE_MESSAGE_DB: {
			// [EN] Read message event enum byte. / [RU] Прочитать байт enum события сообщения.
			idMultiplayerGame::msg_evt_t msg_evt = (idMultiplayerGame::msg_evt_t)msg.ReadByte();
			// [EN] Local two message parameters. / [RU] Локальные два параметра сообщения.
			int parm1, parm2;
			// [EN] Read first parameter byte. / [RU] Прочитать первый байт параметра.
			parm1 = msg.ReadByte( );
			// [EN] Read second parameter byte. / [RU] Прочитать второй байт параметра.
			parm2 = msg.ReadByte( );
			// [EN] Print message event locally. / [RU] Напечатать событие сообщения локально.
			mpGame.PrintMessageEvent( -1, msg_evt, parm1, parm2 );
			// [EN] End DB case. / [RU] Конец случая БД.
			break;
		}
		// [EN] Reliable entity network event from server. / [RU] Сетевое событие сущности от сервера.
		case GAME_RELIABLE_MESSAGE_EVENT: {
			// [EN] Local allocated event pointer. / [RU] Локальный указатель нового события.
			entityNetEvent_t *event;

			// [EN] Existing comment translated: allocate new event. / [RU] Перевод комментария: выделить новое событие.
			// allocate new event
			// [EN] Take event node from allocator. / [RU] Взять узел события из аллокатора.
			event = eventQueue.Alloc();
			// [EN] Enqueue with OUTOFORDER_IGNORE (append in arrival order). / [RU] Добавить в очередь с OUTOFORDER_IGNORE (в порядке прихода).
			eventQueue.Enqueue( event, idEventQueue::OUTOFORDER_IGNORE );

			// [EN] Read 32-bit packed spawn id. / [RU] Прочитать 32-битный spawn id.
			event->spawnId = msg.ReadBits( 32 );
			// [EN] Read event id byte. / [RU] Прочитать байт id события.
			event->event = msg.ReadByte();
			// [EN] Read event timestamp long. / [RU] Прочитать long времени события.
			event->time = msg.ReadLong();

			// [EN] Read parameter byte count. / [RU] Прочитать число байт параметров.
			event->paramsSize = msg.ReadBits( idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
			// [EN] Event has payload? / [RU] Есть данные события?
			if ( event->paramsSize ) {
				// [EN] Payload exceeds max allowed size? / [RU] Данные больше допустимого размера?
				if ( event->paramsSize > MAX_EVENT_PARAM_SIZE ) {
					// [EN] Warn invalid param size. / [RU] Предупредить о неверном размере.
					NetworkEventWarning( event, "invalid param size" );
					// [EN] Abort message handling on corruption. / [RU] Прервать обработку при повреждении.
					return;
				}
				// [EN] Byte-align before raw payload read. / [RU] Выровнять по байту перед чтением данных.
				msg.ReadByteAlign();
				// [EN] Copy payload bytes into event buffer. / [RU] Скопировать данные в буфер события.
				msg.ReadData( event->paramsBuf, event->paramsSize );
			}
			// [EN] End event case. / [RU] Конец случая события.
			break;
		}
		// [EN] ServerInfo delta dictionary update. / [RU] Обновление дельта-словаря serverinfo.
		case GAME_RELIABLE_MESSAGE_SERVERINFO: {
			// [EN] Local dictionary for delta apply. / [RU] Локальный словарь для применения дельты.
			idDict info;
			// [EN] Read delta dictionary relative to NULL baseline. / [RU] Прочитать дельта-словарь относительно NULL-базы.
			msg.ReadDeltaDict( info, NULL );
			// [EN] Apply new server info to game. / [RU] Применить новый serverinfo к игре.
			gameLocal.SetServerInfo( info );
			// [EN] End serverinfo case. / [RU] Конец случая serverinfo.
			break;
		}
		// [EN] Server requests map restart. / [RU] Сервер просит перезапустить карту.
		case GAME_RELIABLE_MESSAGE_RESTART: {
			// [EN] Restart current map locally. / [RU] Перезапустить текущую карту локально.
			MapRestart();
			// [EN] End restart case. / [RU] Конец случая рестарта.
			break;
		}
		// [EN] Set tournament spectator line. / [RU] Задать линию турнирного наблюдателя.
		case GAME_RELIABLE_MESSAGE_TOURNEYLINE: {
			// [EN] Read tourney line byte. / [RU] Прочитать байт tourneyLine.
			line = msg.ReadByte( );
			// [EN] Get local player entity. / [RU] Получить сущность локального игрока.
			p = static_cast< idPlayer * >( entities[ clientNum ] );
			// [EN] Player missing? / [RU] Игрока нет?
			if ( !p ) {
				// [EN] Ignore line update. / [RU] Игнорировать обновление.
				break;
			}
			// [EN] Apply tourney line to player. / [RU] Применить tourneyLine к игроку.
			p->tourneyLine = line;
			// [EN] End tourney line case. / [RU] Конец случая tourneyLine.
			break;
		}
		// [EN] Vote started: server sends starter and vote string. / [RU] Голосование начато: сервер шлёт инициатора и строку.
		case GAME_RELIABLE_MESSAGE_STARTVOTE: {
			// [EN] Local vote string buffer. / [RU] Локальный буфер строки голосования.
			char voteString[ MAX_STRING_CHARS ];
			// [EN] Read client slot that started vote (shadows parameter clientNum in this scope). / [RU] Прочитать слот инициатора (перекрывает параметр clientNum в этой области).
			int clientNum = msg.ReadByte( );
			// [EN] Read vote command string. / [RU] Прочитать строку команды голосования.
			msg.ReadString( voteString, sizeof( voteString ) );
			// [EN] Show vote UI/state on client. / [RU] Показать UI/состояние голосования на клиенте.
			mpGame.ClientStartVote( clientNum, voteString );
			// [EN] End start vote case. / [RU] Конец случая старта голосования.
			break;
		}
		// [EN] Vote state update. / [RU] Обновление состояния голосования.
		case GAME_RELIABLE_MESSAGE_UPDATEVOTE: {
			// [EN] Read vote result byte. / [RU] Прочитать байт результата голосования.
			int result = msg.ReadByte( );
			// [EN] Read yes vote count byte. / [RU] Прочитать байт числа голосов «да».
			int yesCount = msg.ReadByte( );
			// [EN] Read no vote count byte. / [RU] Прочитать байт числа голосов «нет».
			int noCount = msg.ReadByte( );
			// [EN] Update vote counts/result in UI. / [RU] Обновить счётчики/результат в UI.
			mpGame.ClientUpdateVote( (idMultiplayerGame::vote_result_t)result, yesCount, noCount );
			// [EN] End update vote case. / [RU] Конец случая обновления голосования.
			break;
		}
		// [EN] Server sends all render portal states. / [RU] Сервер шлёт все состояния порталов.
		case GAME_RELIABLE_MESSAGE_PORTALSTATES: {
			// [EN] Read portal count. / [RU] Прочитать число порталов.
			int numPortals = msg.ReadLong();
			// [EN] Debug assert counts match local map. / [RU] Проверка совпадения числа порталов с картой.
			assert( numPortals == gameRenderWorld->NumPortals() );
			// [EN] Loop over all portal handles. / [RU] Цикл по всем дескрипторам порталов.
			for ( int i = 0; i < numPortals; i++ ) {
				// [EN] Apply portal blocking bits read from message. / [RU] Применить прочитанные биты блокировки портала.
				gameRenderWorld->SetPortalState( (qhandle_t) (i+1), msg.ReadBits( NUM_RENDER_PORTAL_BITS ) );
			}
			// [EN] End portal states case. / [RU] Конец случая состояний порталов.
			break;
		}
		// [EN] Server updates one portal state. / [RU] Сервер обновляет состояние одного портала.
		case GAME_RELIABLE_MESSAGE_PORTAL: {
			// [EN] Read portal handle. / [RU] Прочитать дескриптор портала.
			qhandle_t portal = msg.ReadLong();
			// [EN] Read blocking bits. / [RU] Прочитать биты блокировки.
			int blockingBits = msg.ReadBits( NUM_RENDER_PORTAL_BITS );
			// [EN] Debug assert portal handle is valid. / [RU] Проверка валидности дескриптора портала.
			assert( portal > 0 && portal <= gameRenderWorld->NumPortals() );
			// [EN] Apply portal state. / [RU] Применить состояние портала.
			gameRenderWorld->SetPortalState( portal, blockingBits );
			// [EN] End portal case. / [RU] Конец случая портала.
			break;
		}
		// [EN] Multiplayer start state data. / [RU] Данные стартового состояния мультиплеера.
		case GAME_RELIABLE_MESSAGE_STARTSTATE: {
			// [EN] Let multiplayer read initial match state from message. / [RU] Мультиплеер читает начальное состояние матча.
			mpGame.ClientReadStartState( msg );
			// [EN] End start state case. / [RU] Конец случая стартового состояния.
			break;
		}
		// [EN] Multiplayer warmup time data. / [RU] Данные времени разогрева мультиплеера.
		case GAME_RELIABLE_MESSAGE_WARMUPTIME: {
			// [EN] Let multiplayer read warmup remaining time. / [RU] Мультиплеер читает оставшееся время разогрева.
			mpGame.ClientReadWarmupTime( msg );
			// [EN] End warmup time case. / [RU] Конец случая времени разогрева.
			break;
		}
		// [EN] Unknown reliable message id. / [RU] Неизвестный id надёжного сообщения.
		default: {
			// [EN] Fatal error for unknown server->client message. / [RU] Фатальная ошибка неизвестного сообщения сервер->клиент.
			Error( "Unknown server->client reliable message: %d", id );
			// [EN] Unreachable break after Error. / [RU] Недостижимый break после Error.
			break;
		}
	}
}

/*
================
idGameLocal::ClientPrediction
================
*/
/*
================
[EN] idGameLocal::ClientPrediction: advances the client-predicted world by
     one frame out of received snapshots. Initializes empty session command,
     returns early without player, sets player->isLagged when time since last
     server packet exceeds net_clientMaxPrediction, switches gameLocal to
     local client mode, advances framenum/time/previousTime and realClientTime/
     isNewFrame, copies usercmds for all clients, runs ClientPredictionThink
     with TH_PHYSICS on all entities from last snapshot, services pending
     events, draws debug info on new frames, copies global sessionCommand into
     returned gameReturn_t. Directly affects local player movement feel and
     responsiveness before server confirmation.
[RU] idGameLocal::ClientPrediction: продвигает предсказанный клиентский мир
     на кадр от полученных снапшотов. Обнуляет sessionCommand, без игрока
     выходит, ставит player->isLagged при превышении net_clientMaxPrediction,
     включает локальный режим, двигает framenum/time/previousTime и
     realClientTime/isNewFrame, копирует usercmds всех клиентов, запускает
     ClientPredictionThink с TH_PHYSICS для сущностей последнего снапшота,
     обслуживает события, рисует отладку в новых кадрах и копирует
     sessionCommand в gameReturn_t. Напрямую влияет на отзывчивость движения
     локального игрока до подтверждения сервером.
@param clientNum [EN] Local client slot / [RU] Слот локального клиента
@param clientCmds [EN] Array of usercmds for all clients / [RU] Массив usercmd всех клиентов
@param lastPredictFrame [EN] Whether this is final prediction frame / [RU] Последний ли это кадр предсказания
@return [EN] gameReturn_t with session command / [RU] gameReturn_t с sessionCommand
================
*/
gameReturn_t idGameLocal::ClientPrediction( int clientNum, const usercmd_t *clientCmds, bool lastPredictFrame ) {
	// [EN] Local entity iterator. / [RU] Локальный итератор сущностей.
	idEntity *ent;
	// [EN] Local client player pointer. / [RU] Локальный указатель игрока клиента.
	idPlayer *player;
	// [EN] Local return structure. / [RU] Локальная возвращаемая структура.
	gameReturn_t ret;

	// [EN] Initialize empty session command string. / [RU] Инициализировать пустую строку sessionCommand.
	ret.sessionCommand[ 0 ] = '\0';

	// [EN] Get player entity for client slot. / [RU] Получить сущность игрока слота.
	player = static_cast<idPlayer *>( entities[clientNum] );
	// [EN] No player entity? / [RU] Нет сущности игрока?
	if ( !player ) {
		// [EN] Return empty result. / [RU] Вернуть пустой результат.
		return ret;
	}

	// [EN] Existing comment translated: check for local client lag. / [RU] Перевод комментария: проверить задержку локального клиента.
	// check for local client lag
	// [EN] Time since last server packet >= max prediction window? / [RU] Время с последнего пакета >= окна предсказания?
	if ( networkSystem->ClientGetTimeSinceLastPacket() >= net_clientMaxPrediction.GetInteger() ) {
		// [EN] Mark player as lagged. / [RU] Пометить игрока как отстающего.
		player->isLagged = true;
	// [EN] Packet arrived in time. / [RU] Пакет пришёл вовремя.
	} else {
		// [EN] Player not lagged. / [RU] Игрок не отстаёт.
		player->isLagged = false;
	}

	// [EN] Switch to client mode for prediction. / [RU] Переключить в клиентский режим для предсказания.
	InitLocalClient( clientNum );

	// [EN] Existing comment translated: update the game time. / [RU] Перевод комментария: обновить игровое время.
	// update the game time
	// [EN] Advance frame counter by one. / [RU] Увеличить счётчик кадров на 1.
	framenum++;
	// [EN] Previous time becomes current game time. / [RU] Предыдущее время = текущее игровое.
	previousTime = time;
	// [EN] Advance game time by frame duration. / [RU] Увеличить игровое время на длительность кадра.
	time += msec;

	// [EN] Existing comment translated: update the real client time and the new frame flag. / [RU] Перевод комментария: обновить реальное время клиента и флаг нового кадра.
	// update the real client time and the new frame flag
	// [EN] Simulated time passed real time accumulator? / [RU] Симулированное время обогнало реальное?
	if ( time > realClientTime ) {
		// [EN] Advance real client time. / [RU] Продвинуть реальное время клиента.
		realClientTime = time;
		// [EN] This is a new logical frame. / [RU] Это новый логический кадр.
		isNewFrame = true;
	// [EN] Still inside same real frame. / [RU] Всё ещё в том же реальном кадре.
	} else {
		// [EN] Not a new frame. / [RU] Не новый кадр.
		isNewFrame = false;
	}

	// [EN] Existing comment translated: set the user commands for this frame. / [RU] Перевод комментария: задать команды пользователя на кадр.
	// set the user commands for this frame
	// [EN] Copy usercmds for all clients into gameLocal array. / [RU] Скопировать usercmds всех клиентов в массив gameLocal.
	memcpy( usercmds, clientCmds, numClients * sizeof( usercmds[ 0 ] ) );

	// [EN] Existing comment translated: run prediction on all entities from the last snapshot. / [RU] Перевод комментария: выполнить предсказание для всех сущностей последнего снапшота.
	// run prediction on all entities from the last snapshot
	// [EN] Walk snapshotEntities list. / [RU] Обойти список snapshotEntities.
	for( ent = snapshotEntities.Next(); ent != NULL; ent = ent->snapshotNode.Next() ) {
		// [EN] Ensure entity runs physics think. / [RU] Включить физическое мышление сущности.
		ent->thinkFlags |= TH_PHYSICS;
		// [EN] Run client prediction think for entity. / [RU] Выполнить клиентский think предсказания сущности.
		ent->ClientPredictionThink();
	}

	// [EN] Existing comment translated: service any pending events. / [RU] Перевод комментария: обслужить ожидающие события.
	// service any pending events
	// [EN] Dispatch queued game events whose time came. / [RU] Выполнить игровые события с наступившим временем.
	idEvent::ServiceEvents();

	// [EN] Existing comment translated: show any debug info for this frame. / [RU] Перевод комментария: показать отладочную информацию кадра.
	// show any debug info for this frame
	// [EN] Only on new logical frames? / [RU] Только на новых логических кадрах?
	if ( isNewFrame ) {
		// [EN] Draw game debug info. / [RU] Нарисовать отладочную информацию игры.
		RunDebugInfo();
		// [EN] Draw queued debug lines. / [RU] Нарисовать отладочные линии.
		D_DrawDebugLines();
	}

	// [EN] Game set a session command? / [RU] Игра задала sessionCommand?
	if ( sessionCommand.Length() ) {
		// [EN] Copy session command into return structure. / [RU] Скопировать sessionCommand в возвращаемую структуру.
		strncpy( ret.sessionCommand, sessionCommand, sizeof( ret.sessionCommand ) );
	}
	// [EN] Return result to framework. / [RU] Вернуть результат движку.
	return ret;
}

/*
===============
idGameLocal::Tokenize
===============
*/
/*
================
[EN] idGameLocal::Tokenize: splits a semicolon-separated string `in` into
     lowercase tokens appended to `out`. Copies input into fixed buffer,
     walks tokens separated by ';', lowercases each token with idStr::ToLower,
     appends to list, advances until no more separators. Used for pak download
     URL tables (net_serverDlTable and requested paks); wrong parsing breaks
     HTTP pak download redirects.
[RU] idGameLocal::Tokenize: разбивает строку `in` через ';' на токены в нижнем
     регистре и добавляет в `out`. Копирует вход в буфер, идёт по токенам,
     переводит каждый в нижний регистр через idStr::ToLower, добавляет в
     список и идёт дальше до конца разделителей. Используется для таблиц URL
     загрузки pak (net_serverDlTable и запрошенных paks); ошибка ломает
     HTTP-редиректы загрузки pak.
@param out [EN] Output list of tokens / [RU] Выходной список токенов
@param in [EN] Semicolon-separated input string / [RU] Входная строка через ';'
================
*/
void idGameLocal::Tokenize( idStrList &out, const char *in ) {
	// [EN] Local fixed copy of input string. / [RU] Локальная копия входной строки.
	char buf[ MAX_STRING_CHARS ];
	// [EN] Local token start pointer and next ';' pointer. / [RU] Локальные указатели начала токена и следующей ';'.
	char *token, *next;

	// [EN] Copy input into mutable buffer safely. / [RU] Безопасно скопировать вход в изменяемый буфер.
	idStr::Copynz( buf, in, MAX_STRING_CHARS );
	// [EN] Start token at buffer beginning. / [RU] Начать токен с начала буфера.
	token = buf;
	// [EN] Find first semicolon separator. / [RU] Найти первую точку с запятой.
	next = strchr( token, ';' );
	// [EN] While a token pointer remains. / [RU] Пока есть указатель токена.
	while ( token ) {
		// [EN] Separator found? / [RU] Разделитель найден?
		if ( next ) {
			// [EN] Null-terminate current token in place. / [RU] Завершить токен нулём на месте.
			*next = '\0';
		}
		// [EN] Lowercase token for case-insensitive matching. / [RU] Перевести токен в нижний регистр для сравнения.
		idStr::ToLower( token );
		// [EN] Append token to output list. / [RU] Добавить токен в выходной список.
		out.Append( token );
		// [EN] More tokens after separator? / [RU] Есть ещё токены после разделителя?
		if ( next ) {
			// [EN] Next token starts after the semicolon. / [RU] Следующий токен начинается после ';'.
			token = next + 1;
			// [EN] Find following semicolon. / [RU] Найти следующую ';'.
			next = strchr( token, ';' );
		// [EN] Last token. / [RU] Последний токен.
		} else {
			// [EN] End token loop. / [RU] Завершить цикл токенов.
			token = NULL;
		}
	}
}

/*
===============
idGameLocal::DownloadRequest
===============
*/
/*
================
[EN] idGameLocal::DownloadRequest: server policy for HTTP pak downloads
     requested by a client. Returns false when net_serverDownload is 0.
     Mode 1 redirects to single si_serverURL ("1;url"), warning if URL empty.
     Mode 2 builds "2;" table: tokenizes net_serverDlTable and requested paks
     (first token is game pak or empty; empty tokens preserve requested pak
     order), matches each pak name against table using FilenameCompare, appends
     base URL + matched path to reply; unmatched pak logs message and leaves
     empty token; writes reply into urls and returns true. Controls whether/how
     clients can auto-download missing paks from the server.
[RU] idGameLocal::DownloadRequest: политика сервера для HTTP-загрузки pak,
     запрошенной клиентом. Возвращает false при net_serverDownload==0.
     Режим 1 перенаправляет на один si_serverURL ("1;url"), при пустом URL
     предупреждает. Режим 2 собирает таблицу "2;": токенизирует
     net_serverDlTable и запрошенные paks (первый токен — game pak или пустой;
     пустые токены сохраняют порядок), сравнивает имена через FilenameCompare,
     добавляет base URL + путь в ответ; ненайденный pak логирует и оставляет
     пустой токен; ответ пишется в urls, возвращается true. Определяет,
     смогут ли клиенты скачать недостающие pak.
@param IP [EN] Client IP for logs / [RU] IP клиента для логов
@param guid [EN] Client GUID / [RU] GUID клиента
@param paks [EN] Semicolon-separated requested pak names / [RU] Запрошенные имена pak через ';'
@param urls [EN] Output URL list string / [RU] Выходная строка списка URL
@return [EN] true if download table/redirect was produced / [RU] true если таблица/редирект сформированы
================
*/
bool idGameLocal::DownloadRequest( const char *IP, const char *guid, const char *paks, char urls[ MAX_STRING_CHARS ] ) {
	// [EN] Server download feature disabled (cvar 0)? / [RU] Загрузка сервером выключена (cvar 0)?
	if ( !cvarSystem->GetCVarInteger( "net_serverDownload" ) ) {
		// [EN] Refuse download. / [RU] Отказать в загрузке.
		return false;
	}
	// [EN] Single-URL redirect mode? / [RU] Режим редиректа на один URL?
	if ( cvarSystem->GetCVarInteger( "net_serverDownload" ) == 1 ) {
		// [EN] Existing comment translated: 1 = single URL redirect. / [RU] Перевод комментария: 1 — редирект на один URL.
		// 1: single URL redirect
		// [EN] si_serverURL empty? / [RU] si_serverURL пуст?
		if ( !strlen( cvarSystem->GetCVarString( "si_serverURL" ) ) ) {
			// [EN] Warn missing server URL. / [RU] Предупредить об отсутствии URL.
			common->Warning( "si_serverURL not set" );
			// [EN] Refuse download. / [RU] Отказать в загрузке.
			return false;
		}
		// [EN] Format "1;<url>" into output buffer. / [RU] Записать "1;<url>" в выходной буфер.
		idStr::snPrintf( urls, MAX_STRING_CHARS, "1;%s", cvarSystem->GetCVarString( "si_serverURL" ) );
		// [EN] Redirect ready. / [RU] Редирект готов.
		return true;
	// [EN] Mode 2: table of pak URLs (or any other nonzero value). / [RU] Режим 2: таблица URL pak-ов (или другое ненулевое значение).
	} else {
		// 2: table of pak URLs
		// first token is the game pak if request, empty if not requested by the client
		// there may be empty tokens for paks the server couldn't pinpoint - the order matters
		// [EN] Existing comments above translated: 2 = table of pak URLs; first token is the game pak if requested, empty if not requested by client; there may be empty tokens for paks the server could not pinpoint — order matters. / [RU] Перевод комментариев выше: 2 — таблица URL pak-ов; первый токен — game pak, если запрошен, пустой если клиент не просил; пустые токены для неопознанных pak — порядок важен.
		// [EN] Start reply with table version prefix "2;". / [RU] Начать ответ с префикса таблицы "2;".
		idStr reply = "2;";
		// [EN] Local lists: download URL table and requested pak names. / [RU] Локальные списки: таблица URL и запрошенные pak-и.
		idStrList dlTable, pakList;
		// [EN] Local loop indices for paks and table entries. / [RU] Локальные индексы циклов по pak и таблице.
		int i, j;

		// [EN] Parse configured download table cvar into lowercase tokens. / [RU] Разобрать cvar таблицы загрузки в токены нижнего регистра.
		Tokenize( dlTable, cvarSystem->GetCVarString( "net_serverDlTable" ) );
		// [EN] Parse requested pak list into lowercase tokens. / [RU] Разобрать запрошенные pak-и в токены нижнего регистра.
		Tokenize( pakList, paks );

		// [EN] Loop over every requested pak token (preserving positions). / [RU] Цикл по запрошенным pak-токенам (с сохранением позиций).
		for ( i = 0; i < pakList.Num(); i++ ) {
			// [EN] Not first token? / [RU] Не первый токен?
			if ( i > 0 ) {
				// [EN] Append semicolon separator before next token. / [RU] Добавить ';' перед следующим токеном.
				reply += ";";
			}
			// [EN] Empty token (game pak not requested or unknown pak)? / [RU] Пустой токен (game pak не запрошен или неизвестный pak)?
			if ( pakList[ i ][ 0 ] == '\0' ) {
				// [EN] First token is game pak slot? / [RU] Первый токен — слот game pak?
				if ( i == 0 ) {
					// [EN] Existing comment translated: pak 0 always misses when client doesn't ask for game bin. / [RU] Перевод комментария: pak 0 всегда пустой, если клиент не просит game bin.
					// pak 0 will always miss when client doesn't ask for game bin
					// [EN] Debug log no game pak request. / [RU] Отладочный лог: запроса game pak нет.
					common->DPrintf( "no game pak request\n" );
				// [EN] Other empty pak slot. / [RU] Другой пустой слот pak.
				} else {
					// [EN] Debug log missing requested pak index. / [RU] Отладочный лог пропущенного pak.
					common->DPrintf( "no pak %d\n", i );
				}
				// [EN] Leave reply token empty and continue. / [RU] Оставить токен ответа пустым и продолжить.
				continue;
			}
			// [EN] Search download table for matching pak filename. / [RU] Искать совпадающее имя pak в таблице.
			for ( j = 0; j < dlTable.Num(); j++ ) {
				// [EN] Case-insensitive filename compare; zero means match. / [RU] Сравнение имён без учёта регистра; 0 — совпадение.
				if ( !fileSystem->FilenameCompare( pakList[ i ], dlTable[ j ] ) ) {
					// [EN] Match found, stop searching. / [RU] Совпадение найдено, прекратить поиск.
					break;
				}
			}
			// [EN] Reached end without match? / [RU] Дошли до конца без совпадения?
			if ( j == dlTable.Num() ) {
				// [EN] Log unmatched requested pak. / [RU] Залогировать ненайденный pak.
				common->Printf( "download for %s: pak not matched: %s\n", IP, pakList[ i ].c_str() );
			// [EN] Match found in table. / [RU] Совпадение в таблице найдено.
			} else {
				// [EN] Read base download URL from cvar. / [RU] Прочитать базовый URL загрузки из cvar.
				idStr url = cvarSystem->GetCVarString( "net_serverDlBaseURL" );
				// [EN] Append matched table path to base URL. / [RU] Добавить путь из таблицы к базовому URL.
				url.AppendPath( dlTable[ j ] );
				// [EN] Append resulting URL token to reply. / [RU] Добавить URL в ответ.
				reply += url;
				// [EN] Debug log resolved URL for IP. / [RU] Отладочный лог URL для IP.
				common->DPrintf( "download for %s: %s\n", IP, url.c_str() );
			}
		}

		// [EN] Copy reply table into output urls buffer safely. / [RU] Безопасно скопировать таблицу ответа в выходной буфер urls.
		idStr::Copynz( urls, reply, MAX_STRING_CHARS );
		// [EN] Table reply ready. / [RU] Таблица ответа готова.
		return true;
	}
	// [EN] Unreachable final return false. / [RU] Недостижимый финальный return false.
	return false;
}

/*
===============
idEventQueue::Alloc
===============
*/
/*
================
[EN] idEventQueue::Alloc: obtains an entityNetEvent_t node from the block
     allocator and clears its prev/next links so it is ready to be enqueued.
     Used by event and saved-event queues; bad allocation would corrupt event
     delivery.
[RU] idEventQueue::Alloc: получает узел entityNetEvent_t из блочного
     аллокатора и очищает ссылки prev/next, подготавливая к добавлению в
     очередь. Используется очередями событий и сохранённых событий; ошибка
     ломает доставку событий.
================
*/
entityNetEvent_t* idEventQueue::Alloc() {
	// [EN] Allocate raw event node from block allocator. / [RU] Выделить узел события из блочного аллокатора.
	entityNetEvent_t* event = eventAllocator.Alloc();
	// [EN] Clear previous link. / [RU] Очистить ссылку назад.
	event->prev = NULL;
	// [EN] Clear next link. / [RU] Очистить ссылку вперёд.
	event->next = NULL;
	// [EN] Return unlinked event node. / [RU] Вернуть отвязанный узел события.
	return event;
}

/*
===============
idEventQueue::Free
===============
*/
/*
================
[EN] idEventQueue::Free: returns an event node to the block allocator.
     Stock code asserts the node is unlinked (next and prev are NULL) so a
     still-queued event cannot be freed accidentally (which would corrupt the
     queue). Turns off release-build assertion safety net only in debug.
[RU] idEventQueue::Free: возвращает узел события в блочный аллокатор.
     Оригинал проверяет assert'ом, что узел отвязан (next и prev равны NULL),
     чтобы случайно не освободить событие, ещё стоящее в очереди (это сломало
     бы очередь). Проверка работает только в отладочной сборке.
================
*/
void idEventQueue::Free( entityNetEvent_t *event ) {
	// [EN] Existing comment translated: should only be called on an unlinked event. / [RU] Перевод комментария: вызывать только для отвязанного события.
	// should only be called on an unlinked event!
	// [EN] Assert node is not still in linked list. / [RU] Проверить, что узел не в списке.
	assert( !event->next && !event->prev );
	// [EN] Return node to allocator. / [RU] Вернуть узел в аллокатор.
	eventAllocator.Free( event );
}

/*
===============
idEventQueue::Shutdown
===============
*/
/*
================
[EN] idEventQueue::Shutdown: frees all allocated event blocks via
     eventAllocator.Shutdown then resets queue head/tail via Init. Called on
     map shutdown/init to avoid leaking queued network events.
[RU] idEventQueue::Shutdown: освобождает все блоки событий через
     eventAllocator.Shutdown и сбрасывает голову/хвост очереди через Init.
     Вызывается при выключении/инициализации карты, чтобы не утекали
     накопленные сетевые события.
================
*/
void idEventQueue::Shutdown() {
	// [EN] Release all blocks owned by event allocator. / [RU] Освободить все блоки аллокатора событий.
	eventAllocator.Shutdown();
	// [EN] Reset start/end pointers. / [RU] Сбросить указатели start/end.
	this->Init();
}

/*
===============
idEventQueue::Init
===============
*/
/*
================
[EN] idEventQueue::Init: sets empty queue head (start) and tail (end) to
     NULL. Does not free previously allocated nodes; Shutdown does that.
[RU] idEventQueue::Init: обнуляет голову (start) и хвост (end) пустой очереди.
     Не освобождает ранее выделенные узлы; это делает Shutdown.
================
*/
void idEventQueue::Init( void ) {
	// [EN] Empty queue head. / [RU] Пустая голова очереди.
	start = NULL;
	// [EN] Empty queue tail. / [RU] Пустой хвост очереди.
	end = NULL;
}

/*
===============
idEventQueue::Dequeue
===============
*/
/*
================
[EN] idEventQueue::Dequeue: removes and returns the head event (FIFO),
     updates head to next, clears new head's prev (or tail if empty), clears
     removed event's links and returns it; returns NULL if queue empty. The
     caller then usually calls Free. Controls event ordering delivery.
[RU] idEventQueue::Dequeue: извлекает и возвращает головное событие (FIFO),
     сдвигает голову на следующее, очищает prev у новой головы (или хвост при
     опустошении), отвязывает извлечённое событие и возвращает его; NULL если
     очередь пуста. Вызывающий затем обычно вызывает Free. Определяет порядок
     доставки событий.
================
*/
entityNetEvent_t* idEventQueue::Dequeue( void ) {
	// [EN] Candidate head event. / [RU] Кандидат — головное событие.
	entityNetEvent_t* event = start;
	// [EN] Queue empty? / [RU] Очередь пуста?
	if ( !event ) {
		// [EN] Return NULL for empty queue. / [RU] Вернуть NULL для пустой очереди.
		return NULL;
	}

	// [EN] Advance head to next event. / [RU] Сдвинуть голову на следующее событие.
	start = start->next;

	// [EN] Queue became empty? / [RU] Очередь стала пустой?
	if ( !start ) {
		// [EN] Clear tail pointer too. / [RU] Очистить и хвост.
		end = NULL;
	// [EN] New head exists. / [RU] Новая голова есть.
	} else {
		// [EN] New head has no previous node. / [RU] У новой головы нет предыдущего.
		start->prev = NULL;
	}

	// [EN] Unlink dequeued event next pointer. / [RU] Отвязать next извлечённого события.
	event->next = NULL;
	// [EN] Unlink dequeued event prev pointer. / [RU] Отвязать prev извлечённого события.
	event->prev = NULL;

	// [EN] Return dequeued event. / [RU] Вернуть извлечённое событие.
	return event;
}

/*
===============
idEventQueue::RemoveLast
===============
*/
/*
================
idEventQueue::RemoveLast
[EN] Removes and returns the tail event (LIFO end). Updates end to prev,
     clears new tail's next (or head if emptied), clears removed links and
     returns it; returns NULL if empty. Used by OUTOFORDER_DROP handling to
     discard out-of-order newer queued events.
[RU] Удаляет и возвращает хвостовое событие. Сдвигает end на prev, очищает
     next у нового хвоста (или start при опустошении), отвязывает удалённое
     событие и возвращает его; NULL если очередь пуста. Используется в
     OUTOFORDER_DROP для отбрасывания более поздних событий.
================
*/
entityNetEvent_t* idEventQueue::RemoveLast( void ) {
	// [EN] Candidate tail event. / [RU] Кандидат — хвостовое событие.
	entityNetEvent_t *event = end;
	// [EN] Queue empty? / [RU] Очередь пуста?
	if ( !event ) {
		// [EN] Return NULL. / [RU] Вернуть NULL.
		return NULL;
	}

	// [EN] Move tail pointer back to previous event. / [RU] Сдвинуть хвост на предыдущее событие.
	end = event->prev;

	// [EN] Queue became empty? / [RU] Очередь стала пустой?
	if ( !end ) {
		// [EN] Clear head pointer too. / [RU] Очистить и голову.
		start = NULL;
	// [EN] New tail exists. / [RU] Новый хвост есть.
	} else {
		// [EN] New tail has no next node. / [RU] У нового хвоста нет следующего.
		end->next = NULL;
	}

	// [EN] Unlink removed event next. / [RU] Отвязать next удалённого события.
	event->next = NULL;
	// [EN] Unlink removed event prev. / [RU] Отвязать prev удалённого события.
	event->prev = NULL;

	// [EN] Return removed tail event. / [RU] Вернуть удалённое хвостовое событие.
	return event;
}

/*
===============
idEventQueue::Enqueue
===============
*/
/*
================
[EN] idEventQueue::Enqueue: adds event to doubly-linked queue according to
     out-of-order policy. OUTOFORDER_DROP walks backward from tail removing
     (Free) events with time > new event time, logging each removal, then
     appends; OUTOFORDER_SORT inserts event before first node with greater
     time (untested per comment); any other behavior simply appends. Maintains
     start/end and prev/next consistency; errors here can drop or reorder
     entity network events and cause multiplayer desync.
[RU] idEventQueue::Enqueue: добавляет событие в двусвязную очередь по политике
     out-of-order. OUTOFORDER_DROP идёт с хвоста, удаляя (Free) события с
     временем > нового, логируя каждое, затем добавляет в конец;
     OUTOFORDER_SORT вставляет перед первым узлом с большим временем (по
     комментарию не тестировалось); иначе просто в конец. Поддерживает
     start/end и связи prev/next; ошибка теряет/переупорядочивает события и
     вызывает рассинхрон.
@param event [EN] Event node to enqueue / [RU] Узел события для добавления
@param behaviour [EN] Out-of-order policy / [RU] Политика обработки нарушения порядка
================
*/
void idEventQueue::Enqueue( entityNetEvent_t *event, outOfOrderBehaviour_t behaviour ) {
	// [EN] Drop older/newer out-of-order queued events? / [RU] Отбрасывать события, нарушающие порядок?
	if ( behaviour == OUTOFORDER_DROP ) {
		// [EN] Existing comments translated: go backwards through the queue and determine if there are any out-of-order events. / [RU] Перевод комментариев: пройти очередь назад и определить, есть ли события, нарушающие порядок.
		// go backwards through the queue and determine if there are
		// any out-of-order events
		// [EN] Tail exists and its time is later than new event time? / [RU] Хвост есть и его время позже времени нового события?
		while ( end && end->time > event->time ) {
			// [EN] Remove offending tail event. / [RU] Извлечь конфликтующий хвост.
			entityNetEvent_t *outOfOrder = RemoveLast();
			// [EN] Debug log removed out-of-order event and game time. / [RU] Отладочный лог удалённого события и времени игры.
			common->DPrintf( "WARNING: new event with id %d ( time %d ) caused removal of event with id %d ( time %d ), game time = %d.\n", event->event, event->time, outOfOrder->event, outOfOrder->time, gameLocal.time );
			// [EN] Return removed event node to allocator. / [RU] Вернуть удалённый узел в аллокатор.
			Free( outOfOrder );
		}
	// [EN] Sort insertion requested and queue non-empty? / [RU] Запрошена сортированная вставка и очередь не пуста?
	} else if ( behaviour == OUTOFORDER_SORT && end ) {
		// [EN] Existing comments translated: NOT TESTED — sorting out-of-order packets hasn't been tested yet; wasn't strictly necessary for the patch fix. / [RU] Перевод комментариев: НЕ ПРОВЕРЕНО — сортировка пакетов не тестировалась; для исправления патча не требовалась.
		// NOT TESTED -- sorting out of order packets hasn't been
		//				 tested yet... wasn't strictly necessary for
		//				 the patch fix.
		// [EN] Start search from tail. / [RU] Начать поиск с хвоста.
		entityNetEvent_t *cur = end;
		// [EN] Existing comment translated: iterate until we find a time < the new event's. / [RU] Перевод комментария: идти назад до узла с временем меньше времени нового события.
		// iterate until we find a time < the new event's
		// [EN] While previous nodes have later time, move backward. / [RU] Пока предыдущие узлы позже по времени, идти назад.
		while ( cur && cur->time > event->time ) {
			// [EN] Step to previous node. / [RU] Шаг к предыдущему узлу.
			cur = cur->prev;
		}
		// [EN] Ran off the front? / [RU] Вышли за начало?
		if ( !cur ) {
			// [EN] Existing comment translated: add to start. / [RU] Перевод комментария: добавить в начало.
			// add to start
			// [EN] New event next is current head. / [RU] Next нового события — текущая голова.
			event->next = start;
			// [EN] New event has no prev. / [RU] У нового события нет prev.
			event->prev = NULL;
			// [EN] New event becomes head. / [RU] Новое событие становится головой.
			start = event;
		// [EN] Insertion position after cur found. / [RU] Позиция после cur найдена.
		} else {
			// [EN] Existing comment translated: insert. / [RU] Перевод комментария: вставить.
			// insert
			// [EN] New event prev is cur. / [RU] Prev нового события — cur.
			event->prev = cur;
			// [EN] New event next is cur's next. / [RU] Next нового события — next узла cur.
			event->next = cur->next;
			// [EN] Cur now points forward to new event. / [RU] Cur теперь указывает на новое событие.
			cur->next = event;
		}
		// [EN] Sorted insertion done. / [RU] Сортированная вставка завершена.
		return;
	}

	// [EN] Existing comment translated: add the new event (at tail). / [RU] Перевод комментария: добавить новое событие (в хвост).
	// add the new event
	// [EN] New event has no next. / [RU] У нового события нет next.
	event->next = NULL;
	// [EN] New event starts with no prev; set below if tail exists. / [RU] Сначала prev пуст; ниже задаётся при наличии хвоста.
	event->prev = NULL;

	// [EN] Queue non-empty? / [RU] Очередь не пуста?
	if ( end ) {
		// [EN] Old tail points to new event. / [RU] Старый хвост указывает на новое событие.
		end->next = event;
		// [EN] New event prev is old tail. / [RU] Prev нового события — старый хвост.
		event->prev = end;
	// [EN] Empty queue. / [RU] Очередь пуста.
	} else {
		// [EN] New event is also head. / [RU] Новое событие — и голова тоже.
		start = event;
	}
	// [EN] New event becomes tail. / [RU] Новое событие становится хвостом.
	end = event;
}
