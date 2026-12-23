#ifndef NET_MINECRAFT_NETWORK_PACKET__MoveEntityPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__MoveEntityPacket_H__

#include "../Packet.h"

class MoveEntityPacket : public Packet
{
public:
    MoveEntityPacket() : Packet(UNRELIABLE_SEQUENCED, MovementChannel), hasRot(false) {}

    // PACKET_MOVEENTITY is unknown and undefined (and not used)
    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_MOVEENTITY));
    }

    void read(RakNet::BitStream* bitStream) override {};

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (MoveEntityPacket*)this);
    }

    int entityId = 0;
    float x = 0, y = 0, z = 0;
    float xRot = 0;
    float yRot = 0;
    bool hasRot;
};

class MoveEntityPacket_PosRot : public MoveEntityPacket
{
    using super = MoveEntityPacket;

public:
    MoveEntityPacket_PosRot() { hasRot = true; }

    //MoveEntityPacket_PosRot(int entityId, float x, float y, float z, float yRot, float xRot) {
    //  set(entityId, x, y, z, yRot, xRot);
    //}

    MoveEntityPacket_PosRot(const Entity* e) { set(e->entityId, e->x, e->y - e->heightOffset, e->z, e->yRot, e->xRot); }

    void set(int entityId, float x, float y, float z, float yRot, float xRot) {
        this->entityId = entityId;
        this->x = x;
        this->y = y;
        this->z = z;
        this->xRot = xRot;
        this->yRot = yRot;
    }

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_MOVEENTITY_POSROT));

        bitStream->Write(entityId);
        bitStream->Write(x);
        bitStream->Write(y);
        bitStream->Write(z);
        bitStream->Write(yRot);
        bitStream->Write(xRot);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(entityId);
        bitStream->Read(x);
        bitStream->Read(y);
        bitStream->Read(z);
        bitStream->Read(yRot);
        bitStream->Read(xRot);
    }
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__MoveEntityPacket_H__*/
