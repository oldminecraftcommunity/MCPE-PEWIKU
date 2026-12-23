#ifndef NET_MINECRAFT_NETWORK_PACKET__SetEntityLinkPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__SetEntityLinkPacket_H__

#include "../Packet.h"

// Who rides whom. Not handled: there is nothing to ride
class SetEntityLinkPacket : public Packet
{
public:
    static constexpr int RIDING = 0;

    int riderId = 0;
    // 0 when the rider gets off
    int riddenId = 0;
    int type = 0;

    SetEntityLinkPacket() : Packet(RELIABLE_ORDERED) {}

    SetEntityLinkPacket(int type, int riderId, int riddenId)
        : Packet(RELIABLE_ORDERED), riderId(riderId), riddenId(riddenId), type(type) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_SETENTITYLINK));
        bitStream->Write(riderId);
        bitStream->Write(riddenId);
        bitStream->Write(type);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(riderId);
        bitStream->Read(riddenId);
        bitStream->Read(type);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (SetEntityLinkPacket*)this);
    }
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__SetEntityLinkPacket_H__*/
