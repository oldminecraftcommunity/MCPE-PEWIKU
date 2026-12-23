#ifndef NET_MINECRAFT_NETWORK_PACKET__AnimatePacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__AnimatePacket_H__

#include "../Packet.h"

class AnimatePacket : public Packet
{
public:
    static constexpr int Swing = 1;
    static constexpr int WAKE_UP = 3;

    int entityId = 0;
    char action = 0;

    AnimatePacket() = default;

    AnimatePacket(int action, int entityId) : entityId(entityId), action(static_cast<char>(action)) {}
    AnimatePacket(int action, Entity* e) : entityId(e->entityId), action(static_cast<char>(action)) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_ANIMATE));

        bitStream->Write(action);
        bitStream->Write(entityId);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(action);
        bitStream->Read(entityId);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (AnimatePacket*)this);
    }
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__AnimatePacket_H__*/
