#ifndef NET_MINECRAFT_NETWORK_PACKET__RemoveBlockPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__RemoveBlockPacket_H__

#include "../Packet.h"
#include "../../world/entity/player/Player.h"

class RemoveBlockPacket : public Packet
{
public:
    // the id of the player who is placing the block, used to animate the player
    int entityId = 0;
    int x = 0, z = 0;
    unsigned char y = 0;

    RemoveBlockPacket() = default;

    RemoveBlockPacket(Player* p, int x, int y, int z)
        : Packet(RELIABLE_ORDERED), entityId(p->entityId), x(x), z(z), y((unsigned char)(y & 0xff)) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_REMOVEBLOCK));

        bitStream->Write(entityId);
        bitStream->Write(x);
        bitStream->Write(z);
        bitStream->Write(y);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(entityId);
        bitStream->Read(x);
        bitStream->Read(z);
        bitStream->Read(y);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (RemoveBlockPacket*)this);
    }
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__RemoveBlockPacket_H__*/
