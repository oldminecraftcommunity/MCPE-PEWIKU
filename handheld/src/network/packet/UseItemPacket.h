#ifndef NET_MINECRAFT_NETWORK_PACKET__UseItemPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__UseItemPacket_H__

//package net.minecraft.network.packet;

#include "../Packet.h"
#include "../../world/entity/Entity.h"

#include "../../world/item/ItemInstance.h"

class UseItemPacket : public Packet
{
public:
    // The face of an item that is not used on a block; x, y, z are the direction then
    static constexpr int NO_FACE = 255;

    int x = 0, y = 0, z = 0, face = 0;
    float clickX = 0, clickY = 0, clickZ = 0;
    // Where the player stands
    float playerX = 0, playerY = 0, playerZ = 0;
    int entityId = 0;
    short itemId = 0;
    unsigned char itemData = 0;
    ItemInstance item;

    UseItemPacket() = default;

    UseItemPacket(
        int x, int y, int z, int face, const ItemInstance* item, const Entity& player, float clickX, float clickY,
        float clickZ
    )
        : Packet(RELIABLE_ORDERED),
          x(x),
          y(y),
          z(z),
          face(face),
          clickX(clickX),
          clickY(clickY),
          clickZ(clickZ),
          playerX(player.x),
          playerY(player.y),
          playerZ(player.z),
          entityId(player.entityId),
          itemId(static_cast<short>(item ? item->id : 0)),
          itemData(static_cast<unsigned char>(item ? item->getAuxValue() : 0)) {}

    UseItemPacket(const ItemInstance* item, const Entity& player, const Vec3& aim)
        : Packet(RELIABLE_ORDERED),
          x((int)(aim.x * 32768.0f)),
          y((int)(aim.y * 32768.0f)),
          z((int)(aim.z * 32768.0f)),
          face(NO_FACE),
          clickX(0),
          clickY(0),
          clickZ(0),
          playerX(player.x),
          playerY(player.y),
          playerZ(player.z),
          entityId(player.entityId),
          itemId(static_cast<short>(item ? item->id : 0)),
          itemData(static_cast<unsigned char>(item ? item->getAuxValue() : 0)) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_USEITEM));

        bitStream->Write(x);
        bitStream->Write(y);
        bitStream->Write(z);
        bitStream->Write(face);
        bitStream->Write(itemId);
        bitStream->Write(itemData);
        bitStream->Write(entityId);
        bitStream->Write(clickX);
        bitStream->Write(clickY);
        bitStream->Write(clickZ);
        bitStream->Write(playerX);
        bitStream->Write(playerY);
        bitStream->Write(playerZ);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(x);
        bitStream->Read(y);
        bitStream->Read(z);
        bitStream->Read(face);
        bitStream->Read(itemId);
        bitStream->Read(itemData);
        bitStream->Read(entityId);
        bitStream->Read(clickX);
        bitStream->Read(clickY);
        bitStream->Read(clickZ);
        bitStream->Read(playerX);
        bitStream->Read(playerY);
        bitStream->Read(playerZ);
        item = PacketUtil::makeItemInstance(itemId, 1, itemData);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (UseItemPacket*)this);
    }
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__UseItemPacket_H__*/
