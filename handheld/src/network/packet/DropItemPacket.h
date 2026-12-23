#ifndef NET_MINECRAFT_NETWORK_PACKET__DropItemPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__DropItemPacket_H__

#include "../Packet.h"

class DropItemPacket : public Packet
{
public:
    DropItemPacket() = default;

    DropItemPacket(int entityId, const ItemInstance& item)
        : Packet(RELIABLE_ORDERED), entityId(entityId), dropType(0), item(item) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_DROPITEM));
        bitStream->Write(entityId);
        bitStream->Write(dropType);
        PacketUtil::writeItemInstance(item, bitStream);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(entityId);
        bitStream->Read(dropType);
        item = PacketUtil::readItemInstance(bitStream);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (DropItemPacket*)this);
    }

    int entityId = 0;
    unsigned char dropType = 0;
    ItemInstance item;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__DropItemPacket_H__*/
