#ifndef NET_MINECRAFT_NETWORK_PACKET__RespawnPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__RespawnPacket_H__

#include "../Packet.h"

class RespawnPacket : public Packet
{
public:
    RespawnPacket() = default;

    RespawnPacket(const Player* p) : Packet(RELIABLE_ORDERED), x(p->x), y(p->y), z(p->z), entityId(p->entityId) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_RESPAWN));
        bitStream->Write(entityId);
        bitStream->Write(x);
        bitStream->Write(y);
        bitStream->Write(z);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(entityId);
        bitStream->Read(x);
        bitStream->Read(y);
        bitStream->Read(z);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (RespawnPacket*)this);
    }

    float x = 0;
    float y = 0;
    float z = 0;
    int entityId = 0;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__RespawnPacket_H__*/
