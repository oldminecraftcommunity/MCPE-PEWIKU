#ifndef NET_MINECRAFT_NETWORK_PACKET__AddItemEntityPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__AddItemEntityPacket_H__

//package net.minecraft.network.packet;

#include "../Packet.h"
#include "../../world/entity/item/ItemEntity.h"
#include "../../world/item/ItemInstance.h"
#include "../../util/Mth.h"

class AddItemEntityPacket : public Packet
{
public:
    AddItemEntityPacket() : Packet(RELIABLE_ORDERED) {}

    AddItemEntityPacket(const ItemEntity* itemEntity)
        : Packet(RELIABLE_ORDERED),
          id(itemEntity->entityId),
          x(itemEntity->x),
          y(itemEntity->y),
          z(itemEntity->z),
          itemId(static_cast<short>(itemEntity->item.id)),
          auxValue(static_cast<short>(itemEntity->item.getAuxValue())),
          itemCount(static_cast<unsigned char>(itemEntity->item.count)),
          _xa((signed char)(itemEntity->xd * 128.0)),
          _ya((signed char)(itemEntity->yd * 128.0)),
          _za((signed char)(itemEntity->zd * 128.0)) {}

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(id);
        bitStream->Read(itemId);
        bitStream->Read(itemCount);
        bitStream->Read(auxValue);
        bitStream->Read(x);
        bitStream->Read(y);
        bitStream->Read(z);
        bitStream->Read(_xa);
        bitStream->Read(_ya);
        bitStream->Read(_za);
    }

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_ADDITEMENTITY));
        bitStream->Write(id);
        bitStream->Write(itemId);
        bitStream->Write(itemCount);
        bitStream->Write(auxValue);
        bitStream->Write(x);
        bitStream->Write(y);
        bitStream->Write(z);
        bitStream->Write(_xa);
        bitStream->Write(_ya);
        bitStream->Write(_za);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (AddItemEntityPacket*)this);
    }

    ItemInstance getItem() const { return PacketUtil::makeItemInstance(itemId, itemCount, auxValue); }

    float xa() { return (float)(_xa) / 128.0f; }
    float ya() { return (float)(_ya) / 128.0f; }
    float za() { return (float)(_za) / 128.0f; }

    int id = 0;
    float x = 0, y = 0, z = 0;

    short itemId = 0;
    short auxValue = 0;
    unsigned char itemCount = 0;

private:
    signed char _xa = 0, _ya = 0, _za = 0;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__AddItemEntityPacket_H__*/
