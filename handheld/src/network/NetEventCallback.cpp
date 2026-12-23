#include "NetEventCallback.h"
#include "../world/level/Level.h"
#include "packet/RespawnPacket.h"

//
// Common packet handling implementation for Client and Server
//
/*
void NetEventCallback::handle( const RakNet::RakNetGUID& source, AnimatePacket* packet )
{
    Entity* entity = level->getEntity(packet->entityId);
    if (entity && entity->isPlayer()) {
        Player* player = (Player*) entity;

        switch (packet->action) {
        case AnimatePacket::Swing:
            player->swing();
            break;
        default:
            LOGW("Unknown Animate action: {}\n", static_cast<int>(packet->action));
            break;
        }
    }
}
*/

Player* NetEventCallback::findPlayer(Level* level, int entityId) {
    Entity* e = level->getEntity(entityId);
    if (e) {
        if (e->isPlayer()) return (Player*)e;
        LOGE(
            "Entity: {} is supposed to be a player but is not (type {})!\n", static_cast<const void*>(e),
            e->getEntityTypeId()
        );
    }
    return nullptr;
}

Player* NetEventCallback::findPlayer(Level* level, const RakNet::RakNetGUID* source) {
    for (unsigned int i = 0; i < level->players.size(); ++i)
        if (level->players[i]->owner == *source) return level->players[i];
    return nullptr;
}

Player* NetEventCallback::findPlayer(Level* level, int entityId, const RakNet::RakNetGUID* source) {
    if (entityId != -1)
        if (Player* p = findPlayer(level, entityId)) return p;
    if (source != nullptr)
        if (Player* p = findPlayer(level, source)) return p;
    return nullptr;
}

void NetEventCallback::handle(Level* level, const RakNet::RakNetGUID& source, RespawnPacket* packet) {
    if (Player* p = findPlayer(level, packet->entityId, nullptr)) {
        p->moveTo(packet->x, packet->y, packet->z, p->yRot, p->xRot);
        p->reset();
        p->resetPos(true);
    }
}
