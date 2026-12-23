#ifndef NET_MINECRAFT_NETWORK_PACKET__SetSpawnPositionPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__SetSpawnPositionPacket_H__

#include "../Packet.h"

class SetSpawnPositionPacket : public Packet
{
public:
    int entityId = 0;
    int x = 0, z = 0;
    unsigned char y = 0;

    SetSpawnPositionPacket() = default;

    SetSpawnPositionPacket(int x, int y, int z) : x(x), z(z), y((unsigned char)(y & 0xff)) {}
    SetSpawnPositionPacket(const Pos& pos) : x(pos.x), z(pos.z), y((unsigned char)(pos.y & 0xff)) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_SETSPAWNPOSITION));

        bitStream->Write(x);
        bitStream->Write(z);
        bitStream->Write(y);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(x);
        bitStream->Read(z);
        bitStream->Read(y);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (SetSpawnPositionPacket*)this);
    }
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__SetSpawnPositionPacket_H__*/
