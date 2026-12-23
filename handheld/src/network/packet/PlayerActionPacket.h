#ifndef NET_MINECRAFT_NETWORK_PACKET__PlayerActionPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__PlayerActionPacket_H__

#include "../Packet.h"

class PlayerActionPacket : public Packet
{
public:
    static constexpr int START_DESTROY_BLOCK = 0;
    static constexpr int ABORT_DESTROY_BLOCK = 1;
    static constexpr int STOP_DESTROY_BLOCK = 2;
    static constexpr int GET_UPDATED_BLOCK = 3;
    static constexpr int DROP_ITEM = 4;
    static constexpr int RELEASE_USE_ITEM = 5;
    static constexpr int STOP_SLEEPING = 6;

    PlayerActionPacket() : x(0), y(0), z(0), face(0), action(0), entityId(0) {}

    PlayerActionPacket(int action, int x, int y, int z, int face, int entityId)
        : Packet(RELIABLE_ORDERED), x(x), y(y), z(z), face(face), action(action), entityId(entityId) {}

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(action);
        bitStream->Read(x);
        bitStream->Read(y);
        bitStream->Read(z);
        bitStream->Read(face);
        bitStream->Read(entityId);
    }

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_PLAYERACTION));

        bitStream->Write(action);
        bitStream->Write(x);
        bitStream->Write(y);
        bitStream->Write(z);
        bitStream->Write(face);
        bitStream->Write(entityId);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (PlayerActionPacket*)this);
    }

    int x, y, z, face, action, entityId;
};

#endif /* NET_MINECRAFT_NETWORK_PACKET__PlayerActionPacket_H__ */
