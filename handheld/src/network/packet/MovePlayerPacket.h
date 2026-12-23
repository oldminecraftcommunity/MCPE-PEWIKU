#ifndef NET_MINECRAFT_NETWORK_PACKET__MovePlayerPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__MovePlayerPacket_H__

#include "../Packet.h"

class MovePlayerPacket : public Packet
{
public:
    int entityId = 0;
    float x = 0, y = 0, z = 0, xRot = 0, yRot = 0, yHeadRot = 0;

    MovePlayerPacket() : Packet(UNRELIABLE_SEQUENCED, MovementChannel) {}

    MovePlayerPacket(int entityId, float x, float y, float z, float xRot, float yRot, float yHeadRot)
        : Packet(UNRELIABLE_SEQUENCED, MovementChannel),
          entityId(entityId),
          x(x),
          y(y),
          z(z),
          xRot(xRot),
          yRot(yRot),
          yHeadRot(yHeadRot) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_MOVEPLAYER));

        bitStream->Write(entityId);
        bitStream->Write(x);
        bitStream->Write(y);
        bitStream->Write(z);
        bitStream->Write(yRot);
        bitStream->Write(xRot);
        bitStream->Write(yHeadRot);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(entityId);
        bitStream->Read(x);
        bitStream->Read(y);
        bitStream->Read(z);
        bitStream->Read(yRot);
        bitStream->Read(xRot);
        bitStream->Read(yHeadRot);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (MovePlayerPacket*)this);
    }
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__MovePlayerPacket_H__*/
