
#include "ServerSideNetworkHandler.h"
#include "ChatText.h"
#include "../world/level/Level.h"
#include "../world/level/chunk/LevelChunk.h"
#include "../world/entity/player/Player.h"
#include "../world/entity/player/Inventory.h"
#include "../world/Container.h"
#include "../world/Facing.h"
#include "../world/entity/DamageSource.h"
#include "../world/entity/EntityEvent.h"
#include "../world/inventory/BaseContainerMenu.h"
#include "../world/level/storage/LevelStorage.h"
#include "../util/Mth.h"
#include "packet/PacketInclude.h"
#include "../world/level/tile/entity/TileEntity.h"

#include <cmath>
#include <utility>

#include "RakNetInstance.h"
#include "RefusedUse.h"
#include "../client/Minecraft.h"
#include "../client/player/LocalPlayer.h"
#include "../locale/I18n.h"
#include "../client/gamemode/CreativeMode.h"
#include "../client/gamemode/SurvivalMode.h"
#include <raknet/RakPeerInterface.h>
#include <raknet/PacketPriority.h>
#ifndef STANDALONE_SERVER
#include "../client/sound/SoundEngine.h"
#endif
#include "../server/HostWorld.h"
#include "../server/ServerPlayer.h"
#include "../world/entity/item/FallingTile.h"

#include <algorithm>

// Where a guest may be, the world is from 0 to 256
constexpr float MinPosition = -128.0f;
constexpr float MaxPosition = 384.0f;
constexpr float MaxHeight = 512.0f;

ServerSideNetworkHandler::ServerSideNetworkHandler(
    Minecraft* minecraft, IRakNetInstance* raknetInstance, std::string accessFolder
)
    : minecraft(minecraft),
      raknetInstance(raknetInstance),
      accessFolder(std::move(accessFolder)),
      survivalMode(new SurvivalMode(minecraft)),
      creativeMode(new CreativeMode(minecraft)) {
    rakPeer = raknetInstance->getPeer();
    allowIncomingConnections(false);
}

ServerSideNetworkHandler::~ServerSideNetworkHandler() {
    if (level) {
        level->removeListener(this);
    }

    for (unsigned int i = 0; i < _pendingPlayers.size(); ++i)
        delete _pendingPlayers[i];
}

void ServerSideNetworkHandler::tileChanged(int x, int y, int z) {
    // broadcast change event
    UpdateBlockPacket packet(x, y, z, level->getTile(x, y, z), level->getData(x, y, z));
    raknetInstance->send(packet);

    if (!Tile::isEntityTile[level->getTile(x, y, z)]) return;
    TileEntity* te = level->getTileEntity(x, y, z);
    if (Packet* update = te ? te->getUpdatePacket() : nullptr) raknetInstance->send(update);
}

Packet* ServerSideNetworkHandler::getAddPacketFromEntity(Entity* entity) {
    if (entity->isMob() && !entity->isPlayer()) { //@fix: This code is duplicated. See if it can be unified.
        return new AddMobPacket((Mob*)entity);
    } else if (entity->isPlayer()) {

    } else if (entity->isItemEntity()) {
        AddItemEntityPacket* packet = new AddItemEntityPacket((ItemEntity*)entity);
        entity->xd = packet->xa();
        entity->yd = packet->ya();
        entity->zd = packet->za();
        return packet;
    } else if (entity->isHangingEntity()) {
        return new AddPaintingPacket((Painting*)entity);
    } else {
        int type = entity->getEntityTypeId();
        int data = entity->getAuxData();

        if (EntityTypes::IdFallingTile == type) {
            FallingTile* ft = (FallingTile*)entity;
            data = -(ft->tile | (ft->data << 16));
        }

        AddEntityPacket* packet = new AddEntityPacket(entity, data);
        /*
        entity->xd = packet->xd;
        entity->yd = packet->yd;
        entity->zd = packet->zd;
        */
        return packet;
    }
    return nullptr;
}
void ServerSideNetworkHandler::entityAdded(Entity* e) {
    Packet* packet = getAddPacketFromEntity(e);
    if (packet != nullptr) {
        if (e->isMob() && !e->isPlayer()) {
            redistributePacket(packet, rakPeer->GetMyGUID());
            delete packet;
        } else {
            raknetInstance->send(packet);
            // raknetInstance->send always deletes package
        }
    }
}

void ServerSideNetworkHandler::entityRemoved(Entity* e) {
    if (!e->isPlayer()) { //@fix: This code MIGHT be duplicated. See if it can be unified.
        RemoveEntityPacket packet(e->entityId);
        redistributePacket(&packet, rakPeer->GetMyGUID());
    } else { // Is a player
        RemovePlayerPacket packet((Player*)e);
        redistributePacket(&packet, rakPeer->GetMyGUID());
    }
}

void ServerSideNetworkHandler::redistributePacket(Packet* packet, const RakNet::RakNetGUID& fromPlayer) {
    raknetInstance->sendToOthers(fromPlayer, *packet);
}

void ServerSideNetworkHandler::displayGameMessage(const std::string& source, const std::string& message) {
    minecraft->showMessage(ChatText::read(source, message));
    MessagePacket packet(source, message);
    raknetInstance->send(packet);
}

void ServerSideNetworkHandler::onNewClient(const RakNet::RakNetGUID& clientGuid) {
    LOGV("onNewClient, client guid: {}\n", clientGuid.ToString());
    raknetInstance->holdBack(clientGuid);
}

void ServerSideNetworkHandler::onDisconnect(const RakNet::RakNetGUID& guid) {
    if (const Player* player = level ? getPlayer(guid) : nullptr)
        world->tellEveryone({WorldNotice::Kind::Left, player->name}, player);
    removeGuest(guid);
}

void ServerSideNetworkHandler::removeGuest(const RakNet::RakNetGUID& guid) {
    raknetInstance->letIn(guid);
    std::erase_if(visitors, [&](const Visitor& visitor) { return visitor.guid == guid; });
    if (!level) return;
    LOGV("removeGuest\n");

    delete popPendingPlayer(guid);
    Player* player = getPlayer(guid);
    if (!player) return;

    if (player->containerMenu) static_cast<ServerPlayer*>(player)->doCloseContainer();
    player->stopSleepInBed(true, false, false);
    level->getLevelStorage()->savePlayer(*player);
    world->guestLeaves(*player);
    player->reallyRemoveIfPlayer = true;
    level->removeEntity(player);
    // The others may be asleep already
    level->updateSleepingPlayerList();
    announce();
    tellGuests();
}

void ServerSideNetworkHandler::disconnectCharacter(int characterId) {
    if (characterId == 0) return;
    PlayerList players = level->players;
    players.insert(players.end(), _pendingPlayers.begin(), _pendingPlayers.end());
    for (Player* player : players) {
        if (player->characterId != characterId) continue;

        const RakNet::RakNetGUID guid = player->owner;
        onDisconnect(guid);
        rakPeer->CloseConnection(guid, true);
        return;
    }
}

Player* ServerSideNetworkHandler::createPlayer(const Visitor& visitor, const EntryCheck& check) {
    ServerPlayer* player = new ServerPlayer(minecraft, level);
    player->owner = visitor.guid;
    player->name = visitor.name;
    player->clientId = visitor.clientId;
    player->characterId = check.getCharacterId();
    player->features = visitor.features;

    const bool isKnown = level->getLevelStorage()->loadPlayer(*player);
    player->setCreative(player->getGameType() == GameType::Creative);
    if (isKnown && !player->isAlive()) minecraft->resetPlayer(player);

    // Not inside blocks or other players, the ones that are still joining included
    PlayerList others = level->players;
    others.insert(others.end(), _pendingPlayers.begin(), _pendingPlayers.end());
    player->resetPos(false);
    player->stepAsideFrom(others);
    player->moveTo(player->x, player->y - player->heightOffset, player->z, player->yRot, player->xRot);
    return player;
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, LoginPacket* packet) {
    if (!level) return;
    if (!_allowIncoming) return;
    if (getPlayer(source)) return;

    LOGV("LoginPacket\n");

    //
    // Bad/incompatible client version
    //
    if (packet->clientNetworkVersion < SharedConstants::NetworkProtocolLowestSupportedVersion)
        return sendLoginStatus(source, LoginStatus::Failed_ClientOld);
    if (packet->clientNetworkLowestSupportedVersion > SharedConstants::NetworkProtocolVersion)
        return sendLoginStatus(source, LoginStatus::Failed_ServerOld);

    //
    // Valid client version
    //
    Visitor visitor;
    visitor.guid = source;
    visitor.features = GuestFeatures::read(packet->realmsData.C_String());
    visitor.name = ChatText::cleanName(packet->clientName.C_String());
    // The messages of the game are those without a name
    if (visitor.name.empty()) visitor.name = "Steve";
    visitor.clientId = packet->clientId;
    visitor.check.reset(new EntryCheck(
        *access, level->getLevelData()->getRules(), minecraft->player ? minecraft->player->name : "",
        {visitor.name, visitor.clientId, visitor.features.canAnswerPasswords}
    ));
    std::erase_if(visitors, [&](const Visitor& other) { return other.guid == source; });
    visitors.push_back(std::move(visitor));
    proceed(source);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, PasswordAnswerPacket* packet) {
    for (const Visitor& visitor : visitors) {
        if (visitor.guid != source) continue;
        visitor.check->answer(packet->answer);
        return proceed(source);
    }
}

void ServerSideNetworkHandler::proceed(const RakNet::RakNetGUID& guid) {
    const auto it =
        std::find_if(visitors.begin(), visitors.end(), [&](const Visitor& visitor) { return visitor.guid == guid; });
    if (!level || it == visitors.end()) return;
    if (it->check->getState() == EntryCheck::State::Asking) {
        PasswordRequestPacket request(it->check->getQuestion());
        return raknetInstance->send(guid, request);
    }

    const Visitor visitor = std::move(*it);
    visitors.erase(it);
    if (Player* player = getPlayer(guid)) {
        static_cast<ServerPlayer*>(player)->operatorSalt = visitor.check->getOperatorSalt();
        tellGuests();
    } else if (visitor.check->getState() == EntryCheck::State::Passed) {
        letIn(visitor, *visitor.check);
    } else {
        refuse(guid, visitor.features, visitor.check->getReason());
    }
}

void ServerSideNetworkHandler::letIn(const Visitor& visitor, const EntryCheck& check) {
    sendLoginStatus(visitor.guid, LoginStatus::Success);
    raknetInstance->letIn(visitor.guid);

    delete popPendingPlayer(visitor.guid);
    disconnectCharacter(check.getCharacterId());
    Player* newPlayer = createPlayer(visitor, check);
    _pendingPlayers.push_back(newPlayer);

    StartGamePacket startGame(
        level->getSeed(), level->getLevelData()->getGeneratorVersion(),
        newPlayer->isCreative() ? GameType::Creative : GameType::Survival, newPlayer->entityId, newPlayer->x,
        newPlayer->y - newPlayer->heightOffset, newPlayer->z
    );
    raknetInstance->send(visitor.guid, startGame);
}

void ServerSideNetworkHandler::refuse(
    const RakNet::RakNetGUID& guid, const GuestFeatures& features, DisconnectReason reason
) {
    // It leaves by itself. MCPE 0.8.1 has no other words for a refusal
    if (!features.knowsWorldInfo || reason == DisconnectReason::OldClient)
        return sendLoginStatus(guid, LoginStatus::Failed_ClientOld);

    DisconnectReasonPacket packet(reason);
    raknetInstance->send(guid, packet);
    rakPeer->CloseConnection(guid, true);
}

void ServerSideNetworkHandler::sendLoginStatus(const RakNet::RakNetGUID& guid, int status) {
    LoginStatusPacket packet(status);
    raknetInstance->send(guid, packet);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, ReadyPacket* packet) {
    if (!level) return;

    if (packet->type == ReadyPacket::READY_CLIENTGENERATION) onReady_ClientGeneration(source);

    if (packet->type == ReadyPacket::READY_REQUESTEDCHUNKS) onReady_RequestedChunks(source);
}

void ServerSideNetworkHandler::onReady_ClientGeneration(const RakNet::RakNetGUID& source) {
    Player* newPlayer = popPendingPlayer(source);
    if (!newPlayer) {
        for (int i = 0; i < 3; ++i)
            LOGE("We don't have a user associated with this player!\n");
        return;
    }
    // Create a bitstream that can be used by everyone (after ::reset() )
    RakNet::BitStream bitStream;

    // send level info
    SetTimePacket(*level->getLevelData(), level->getTime()).write(&bitStream);
    rakPeer->Send(&bitStream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, source, false);

    // send all pre-existing players to the new player
    const PlayerList& players = level->players;
    for (unsigned int i = 0; i < players.size(); i++) {
        Player* player = players[i];

        bitStream.Reset();
        AddPlayerPacket(player).write(&bitStream);
        rakPeer->Send(&bitStream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, source, false);

        if (player->getArmorTypeHash()) {
            bitStream.Reset();
            PlayerArmorEquipmentPacket(player).write(&bitStream);
            rakPeer->Send(&bitStream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, source, false);
        }
    }

    level->addEntity(newPlayer);
    announce();
    tellGuests();
    minecraft->showMessage(WorldNotice{WorldNotice::Kind::Joined, newPlayer->name}.toChatLine());

    // Send all Entities to the new player
    for (unsigned int i = 0; i < level->entities.size(); ++i) {
        Entity* e = level->entities[i];
        Packet* packet = getAddPacketFromEntity(e);
        if (packet != nullptr) {
            bitStream.Reset();
            packet->write(&bitStream);
            rakPeer->Send(&bitStream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, source, false);
            delete packet;
        }
    }
    // Then who rides whom, once both are there
    for (unsigned int i = 0; i < level->entities.size(); ++i) {
        Entity* e = level->entities[i];
        if (!e->isRiding()) continue;
        bitStream.Reset();
        SetEntityLinkPacket(SetEntityLinkPacket::RIDING, e->entityId, e->getRiding()->entityId).write(&bitStream);
        rakPeer->Send(&bitStream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, source, false);
    }

    sendWholeInventory(*newPlayer);
    if (newPlayer->hasRespawnPosition()) {
        bitStream.Reset();
        SetSpawnPositionPacket(newPlayer->getRespawnPosition()).write(&bitStream);
        rakPeer->Send(&bitStream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, source, false);
    }

    // broadcast the new player to all other players
    AddPlayerPacket added(newPlayer);
    redistributePacket(&added, source);
    world->checkAccess(*newPlayer);
}

void ServerSideNetworkHandler::sendWholeInventory(Player& player) {
    ContainerSetContentPacket armor(ArmorMenu::CONTAINER_ID, player.armorMenu.getItems());
    raknetInstance->send(player.owner, armor);

    ContainerSetContentPacket inventory(InventoryMenu::CONTAINER_ID, player.inventoryMenu.getItems());
    inventory.hotbar = player.inventory->getHotbar();
    raknetInstance->send(player.owner, inventory);
}

void ServerSideNetworkHandler::sendInventory(Player& player) {
    if (&player == minecraft->player) return;
    sendWholeInventory(player);
    static_cast<ServerPlayer&>(player).skipOldItems(rakPeer->GetAveragePing(player.owner));
}

bool ServerSideNetworkHandler::takesItemsOf(const Player& player) const {
    return &player != minecraft->player && static_cast<const ServerPlayer&>(player).takesItems();
}

//
// Messages to be sent after client has finished applying changes
//
void ServerSideNetworkHandler::onReady_RequestedChunks(const RakNet::RakNetGUID& source) {
    RakNet::BitStream bitStream;
    // Send all TileEntities to the new player
    for (unsigned int i = 0; i < level->tileEntities.size(); ++i) {
        TileEntity* e = level->tileEntities[i];
        Packet* packet = e->getUpdatePacket();
        if (packet != nullptr) {
            bitStream.Reset();
            packet->write(&bitStream);
            rakPeer->Send(&bitStream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, source, false);
            delete packet;
        }
    }
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, MovePlayerPacket* packet) {
    if (!level) return;

    Player* player = getPlayer(source);
    if (!player) return;

    packet->entityId = player->entityId;
    packet->x = Mth::clamp(packet->x, MinPosition, MaxPosition);
    packet->y = Mth::clamp(packet->y, MinPosition, MaxHeight);
    packet->z = Mth::clamp(packet->z, MinPosition, MaxPosition);
    packet->yRot = std::fmod(packet->yRot, 360.0f);
    packet->xRot = std::fmod(packet->xRot, 360.0f);

    player->xd = player->yd = player->zd = 0;
    player->lerpTo(packet->x, packet->y, packet->z, packet->yRot, packet->xRot, 3);
    redistributePacket(packet, source);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, RemoveBlockPacket* packet) {
    if (!level) return;

    Player* player = getPlayer(source);
    if (!player) return;

    player->swing();

    int x = packet->x, y = packet->y, z = packet->z;

    // code copied from GameMode.cpp
    int oldId = level->getTile(x, y, z);
    int data = level->getData(x, y, z);
    Tile* oldTile = Tile::tiles[oldId];
    bool changed = level->setTile(x, y, z, 0);
    if (oldTile != nullptr && changed) {
        level->playSound(
            x + 0.5f, y + 0.5f, z + 0.5f, oldTile->soundType->getBreakSound(),
            (oldTile->soundType->getVolume() + 1) / 2, oldTile->soundType->getPitch() * 0.8f
        );

        if (!player->isCreative() && player->canDestroy(oldTile))
            //oldTile->spawnResources(level, x, y, z, data, 1); //@todo
            oldTile->playerDestroy(level, player, x, y, z, data);

        oldTile->destroy(level, x, y, z, data);
    }
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, RequestChunkPacket* packet) {
    if (!level) return;

    // The world is only for those who were let in
    const auto isSource = [&](const Player* player) { return player->owner == source; };
    if (!getPlayer(source) && std::none_of(_pendingPlayers.begin(), _pendingPlayers.end(), isSource)) return;

    LevelChunk* chunk = level->getChunk(packet->x, packet->z);

    if (!chunk) return;

    ChunkDataPacket cpacket(chunk->x, chunk->z, chunk);

    RakNet::BitStream bitStream;
    cpacket.write(&bitStream);
    rakPeer->Send(&bitStream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, source, false);

    const LevelChunk::TEMap& teMap = chunk->getTileEntityMap();
    for (LevelChunk::TEMapCIterator cit = teMap.begin(); cit != teMap.end(); ++cit) {
        TileEntity* te = cit->second;
        if (Packet* p = te->getUpdatePacket()) raknetInstance->send(source, p);
    }
}

void ServerSideNetworkHandler::levelGenerated(Level* level) {
    this->level = level;

    if (minecraft->player) {
        minecraft->player->owner = rakPeer->GetMyGUID();
    }

    const LevelStorage* storage = level->getLevelStorage();
    const std::string folder = storage ? storage->getFolder() : "";
    access.emplace(accessFolder.empty() ? folder : accessFolder);
    world.reset(new HostWorld(*level, folder, *access, *this));

    level->addListener(this);
#ifndef STANDALONE_SERVER
    allowIncomingConnections(minecraft->options.serverVisible);
#else
    allowIncomingConnections(true);
#endif
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, PlayerEquipmentPacket* packet) {
    if (!level) return;

    Player* player = getPlayer(source);
    if (!player) return;

    player->inventory->selectInventorySlot(
        packet->slot == PlayerEquipmentPacket::NO_SLOT ? Inventory::NO_SLOT : packet->slot
    );
    const ItemInstance* item = player->inventory->getSelected();
    PlayerEquipmentPacket update(player->entityId, item ? item->id : 0, item ? item->getAuxValue() : 0, packet->slot);
    redistributePacket(&update, source);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, PlayerArmorEquipmentPacket* packet) {
    if (!level) return;

    // The armor itself came as ArmorMenu
    Player* player = getPlayer(source);
    if (!player) return;
    PlayerArmorEquipmentPacket update(player);
    redistributePacket(&update, source);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, InteractPacket* packet) {
    if (!level) return;

    Player* player = getPlayer(source);
    Entity* entity = level->getEntity(packet->targetId);
    if (!player || !entity) return;

    if (InteractPacket::Attack == packet->action) {
        player->swing();
        getMode(*player).attack(player, entity);
    }
    if (InteractPacket::Interact == packet->action) {
        player->swing();
        getMode(*player).interact(player, entity);
    }

    packet->sourceId = player->entityId;
    redistributePacket(packet, source);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, AnimatePacket* packet) {
    if (!level) return;

    Player* player = getPlayer(source);
    if (!player) return;

    switch (packet->action) {
    case AnimatePacket::Swing: player->swing(); break;
    default: LOGW("Unknown Animate action: {}\n", static_cast<int>(packet->action)); break;
    }
    packet->entityId = player->entityId;
    redistributePacket(packet, source);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, UseItemPacket* packet) {
    if (!level) return;

    LOGV("UseItemPacket\n");
    Player* player = getPlayer(source);
    if (!player) return;

    const int x = packet->x, y = packet->y, z = packet->z;
    ItemInstance* item = &packet->item;

    if (packet->face == UseItemPacket::NO_FACE) {
        if (item->isNull()) return;
        player->aimDirection.set(x / 32768.0f, y / 32768.0f, z / 32768.0f);
        getMode(*player).useItem(player, level, item);
        return;
    }
    // Items index tables by the face
    if (packet->face < Facing::DOWN || packet->face > Facing::EAST) return;

    Tile* t = Tile::tiles[level->getTile(x, y, z)];
    if (t == Tile::invisible_bedrock) return;
    if (t && t->use(level, x, y, z, player)) return;
    if (item->isNull()) return;

    // The host moves the guest smoothly, so here the guest may still be behind
    const float oldX = player->x, oldY = player->y, oldZ = player->z;
    player->setPos(packet->playerX, packet->playerY, packet->playerZ);
    const bool isUsed = getMode(*player).useSelectedItemOn(
        player, level, x, y, z, packet->face, Vec3(packet->clickX + x, packet->clickY + y, packet->clickZ + z)
    );
    player->setPos(oldX, oldY, oldZ);
    if (!isUsed) RefusedUse::takeBack(*raknetInstance, *player, *packet);

    // No need to send it to the other guests: they get the changed blocks
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, EntityEventPacket* packet) {
    if (!level) return;

    // The host itself decides about the other events
    Player* player = getPlayer(source);
    if (player && packet->eventId == EntityEvent::USE_ITEM_COMPLETE) player->handleEntityEvent(packet->eventId);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, PlayerActionPacket* packet) {
    if (!level) return;
    Player* player = getPlayer(source);
    if (!player) return;

    if (packet->action == PlayerActionPacket::START_DESTROY_BLOCK)
        level->extinguishFire(packet->x, packet->y, packet->z, packet->face);
    else if (packet->action == PlayerActionPacket::RELEASE_USE_ITEM)
        getMode(*player).releaseUsingItem(player);
    else if (packet->action == PlayerActionPacket::STOP_SLEEPING)
        player->stopSleepInBed(true, true, true);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, RespawnPacket* packet) {
    if (!level) return;

    Player* player = getPlayer(source);
    if (!player) return;

    packet->entityId = player->entityId;
    NetEventCallback::handle(level, source, packet);
    redistributePacket(packet, source);
    // MCPE 0.8.1 empties its inventory on death
    if (level->getRule(WorldRule::KeepInventory)) sendInventory(*player);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, DropItemPacket* packet) {
    if (!level) return;

    Player* player = getPlayer(source);
    if (player && !packet->item.isNull()) player->drop(new ItemInstance(packet->item), packet->dropType != 0);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, ContainerSetContentPacket* packet) {
    if (!level) return;

    // A guest sends its items one by one, only the hotbar comes as a whole
    Player* player = getPlayer(source);
    if (player && packet->containerId == InventoryMenu::CONTAINER_ID && takesItemsOf(*player))
        player->inventory->setHotbar(packet->hotbar);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, ContainerClosePacket* packet) {
    if (!level) return;

    Player* p = findPlayer(level, &source);
    if (!p) return;

    if (p != minecraft->player && p->containerMenu && p->containerMenu->containerId == packet->containerId)
        static_cast<ServerPlayer*>(p)->doCloseContainer();
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, ContainerSetSlotPacket* packet) {
    if (!level) return;

    Player* p = findPlayer(level, &source);
    if (!p || p == minecraft->player) return;

    const bool isOwn =
        packet->containerId == InventoryMenu::CONTAINER_ID || packet->containerId == ArmorMenu::CONTAINER_ID;
    if (isOwn && !takesItemsOf(*p)) return;
    if (BaseContainerMenu* menu = p->getMenu(packet->containerId))
        menu->setSlot(packet->slot, &packet->item);
    else
        LOGW("The player has no container {}\n", packet->containerId);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, SetHealthPacket* packet) {
    if (!level) return;

    // The guests tell only changes
    Player* player = getPlayer(source);
    if (!player || packet->health > -32) return;

    const int damage = packet->health - SetHealthPacket::HEALTH_MODIFY_OFFSET;
    if (damage > 0)
        player->hurt(DamageSource(DamageCause::Fall), damage);
    else if (damage < 0)
        player->heal(-damage);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, MessagePacket* packet) {
    if (!level) return;
    const Player* player = getPlayer(source);
    const std::string text = ChatText::clean(packet->message.C_String());
    // The name in the packet may be of someone else
    if (player && !text.empty()) displayGameMessage(player->name, text);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, EntityDataPacket* packet) {
    if (!level || !getPlayer(source)) return;

    // The guests write only on signs
    TileEntity* te = level->getTileEntity(packet->x, packet->y, packet->z);
    if (!TileEntity::isType(te, TileEntityType::Sign)) return;
    redistributePacket(packet, source);
    te->onUpdatePacket(packet->data);
}

void ServerSideNetworkHandler::allowIncomingConnections(bool doAllow) {
    _allowIncoming = doAllow;
    announce();
}

void ServerSideNetworkHandler::announce() {
    const int localPlayers = minecraft->player ? 1 : 0;
    raknetInstance->announceServer(
        _allowIncoming ? minecraft->user->name : "", level ? (int)level->players.size() : localPlayers, getMaxPlayers()
    );
}

WorldSettings* ServerSideNetworkHandler::getWorldSettings() {
    return world.get();
}

WorldPlayers* ServerSideNetworkHandler::getWorldPlayers() {
    return world.get();
}

void ServerSideNetworkHandler::tick() {
    if (world) world->tick();
}

void ServerSideNetworkHandler::reloadFiles() {
    if (world) world->reload();
}

GameMode& ServerSideNetworkHandler::getMode(const Player& player) {
    return player.isCreative() ? *creativeMode : *survivalMode;
}

std::string ServerSideNetworkHandler::getServerName() const {
    return minecraft->user->name;
}

int ServerSideNetworkHandler::getMaxPlayers() const {
    return rakPeer->GetMaximumIncomingConnections() + (minecraft->player ? 1 : 0);
}

WorldPlayer ServerSideNetworkHandler::describe(const Player& player) const {
    WorldPlayer result;
    result.id = player.entityId;
    result.name = player.name;
    result.ownGameType = player.ownGameType;
    result.isSelf = &player == minecraft->player;
    if (result.isSelf) {
        result.role = PlayerRole::Host;
        return result;
    }

    const auto& guest = static_cast<const ServerPlayer&>(player);
    result.isOldClient = !guest.features.knowsWorldInfo;
    if (access->isOperator(player.name)) {
        if (access->isOperatorPassword(guest.operatorSalt))
            result.role = PlayerRole::Operator;
        else
            result.needsPassword = true;
    }
    return result;
}

void ServerSideNetworkHandler::updateGameType(Player& player) {
    const bool isCreative = player.getGameType() == GameType::Creative;
    if (player.isCreative() == isCreative) return;
    if (&player == minecraft->player) return minecraft->setIsCreativeMode(isCreative);

    if (!static_cast<ServerPlayer&>(player).features.knowsWorldInfo) {
        // It switches only at the entry, and until then the host has to treat it as it plays
        MessagePacket message("", I18n::get("multiplayer.gameModeAfterEntry"));
        return raknetInstance->send(player.owner, message);
    }
    player.setCreative(isCreative);
    sendWorldInfo(static_cast<ServerPlayer&>(player));
    sendInventory(player);
}

void ServerSideNetworkHandler::disconnect(Player& player, DisconnectReason reason) {
    const RakNet::RakNetGUID guid = player.owner;
    if (static_cast<ServerPlayer&>(player).features.knowsWorldInfo) {
        DisconnectReasonPacket packet(reason);
        raknetInstance->send(guid, packet);
    }
    removeGuest(guid);
    rakPeer->CloseConnection(guid, true);
}

void ServerSideNetworkHandler::updateOperatorQuestion(Player& player) {
    const auto& guest = static_cast<const ServerPlayer&>(player);
    // A new password is asked for as soon as its mark is ready
    const bool isAsked = access->isOperator(player.name) && access->passwords.get(HostPassword::Operator) &&
                         !access->isOperatorPassword(guest.operatorSalt);
    const auto question = std::find_if(visitors.begin(), visitors.end(), [&](const Visitor& asked) {
        return asked.guid == player.owner;
    });
    if (question != visitors.end()) {
        if (isAsked && !question->check->isOutdated()) return;
        visitors.erase(question);
    }
    if (!isAsked) return;

    Visitor visitor{player.owner, guest.features, player.name, player.clientId};
    visitor.check.reset(new EntryCheck(*access, {visitor.name, visitor.clientId, visitor.features.canAnswerPasswords}));
    visitors.push_back(std::move(visitor));
    proceed(player.owner);
}

std::vector<const Player*> ServerSideNetworkHandler::getReaders() const {
    std::vector<const Player*> readers(level->players.begin(), level->players.end());
    readers.insert(readers.end(), _pendingPlayers.begin(), _pendingPlayers.end());
    if (!minecraft->player) readers.push_back(nullptr);
    return readers;
}

void ServerSideNetworkHandler::tell(const Player* reader, const WorldNotice& notice) {
    if (reader == minecraft->player) return minecraft->showMessage(notice.toChatLine());
    if (static_cast<const ServerPlayer*>(reader)->features.knowsNotices) {
        WorldNoticePacket packet(notice);
        raknetInstance->send(reader->owner, packet);
    } else {
        MessagePacket packet("", ChatText::format(notice.toChatLine()));
        raknetInstance->send(reader->owner, packet);
    }
}

void ServerSideNetworkHandler::tellGuests() {
    AdventureSettingsPacket settings(level->adventureSettings, level->difficulty);
    raknetInstance->send(settings);
    for (const Player* player : level->players)
        if (player != minecraft->player) sendWorldInfo(*static_cast<const ServerPlayer*>(player));
}

void ServerSideNetworkHandler::sendWorldInfo(const ServerPlayer& guest) {
    if (!guest.features.knowsWorldInfo) return;
    WorldInfoPacket packet(world->getInfoFor(guest));
    raknetInstance->send(guest.owner, packet);
}

void ServerSideNetworkHandler::handle(const RakNet::RakNetGUID& source, WorldRequestPacket* packet) {
    if (!level) return;
    if (const Player* player = getPlayer(source)) world->carryOut(packet->request, *player);
}

void ServerSideNetworkHandler::playerDied(Player& player, const DamageSource& source) {
    // HostWorld tells about those whom it kills
    if (source.getCause() == DamageCause::Override || !level->getRule(WorldRule::DeathMessages)) return;
    WorldNotice notice{WorldNotice::Kind::Died, player.name, 0, static_cast<int>(source.getCause())};
    if (Entity* attacker = source.getAttacker(); attacker && attacker != &player) {
        notice.id = attacker->getEntityTypeId();
        if (attacker->isPlayer()) notice.text = static_cast<const Player*>(attacker)->name;
    }
    world->tellEveryone(notice);
}

Player* ServerSideNetworkHandler::popPendingPlayer(const RakNet::RakNetGUID& source) {
    if (!level) {
        LOGE("Could not add player since Level is NULL!\n");
        return nullptr;
    }

    for (unsigned int i = 0; i < _pendingPlayers.size(); ++i) {
        Player* p = _pendingPlayers[i];
        if (p->owner == source) {
            _pendingPlayers.erase(_pendingPlayers.begin() + i);
            return p;
        }
    }
    return nullptr;
}

void ServerSideNetworkHandler::levelEvent(Player* source, int type, int x, int y, int z, int data) {
    LevelEventPacket packet(type, x, y, z, data);
    redistributePacket(&packet, source ? source->owner : rakPeer->GetMyGUID());
}

void ServerSideNetworkHandler::tileEvent(int x, int y, int z, int b0, int b1) {
    TileEventPacket packet(x, y, z, b0, b1);
    raknetInstance->send(packet);
}

Player* ServerSideNetworkHandler::getPlayer(const RakNet::RakNetGUID& source) {
    for (unsigned int i = 0; i < level->players.size(); ++i)
        if (source == level->players[i]->owner) return level->players[i];
    return nullptr;
}
