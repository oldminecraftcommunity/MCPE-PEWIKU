#ifndef NET_MINECRAFT_NETWORK_PACKET__RemoveEntityPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__RemoveEntityPacket_H__

#include "../Packet.h"

class RemoveEntityPacket : public Packet
{
public:
    int entityId = 0;

    RemoveEntityPacket() : Packet(RELIABLE_ORDERED) {}

    RemoveEntityPacket(int entityId) : Packet(RELIABLE_ORDERED), entityId(entityId) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_REMOVEENTITY));

        bitStream->Write(entityId);
    }

    void read(RakNet::BitStream* bitStream) override { bitStream->Read(entityId); }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (RemoveEntityPacket*)this);
    }
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__RemoveEntityPacket_H__*/
