#ifndef NET_MINECRAFT_NETWORK_PACKET__InteractPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__InteractPacket_H__

#include "../Packet.h"

class InteractPacket : public Packet
{
public:
    static constexpr int Interact = 1;
    static constexpr int Attack = 2;

    char action = 0;
    int sourceId = 0;
    int targetId = 0;

    InteractPacket() = default;

    InteractPacket(char action, int sourceId, int targetId)
        : Packet(RELIABLE_ORDERED), action(action), sourceId(sourceId), targetId(targetId) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_INTERACT));

        bitStream->Write(action);
        bitStream->Write(sourceId);
        bitStream->Write(targetId);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(action);
        bitStream->Read(sourceId);
        bitStream->Read(targetId);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (InteractPacket*)this);
    }
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__InteractPacket_H__*/
