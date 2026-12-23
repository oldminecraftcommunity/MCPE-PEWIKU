#ifndef NET_MINECRAFT_NETWORK_PACKET__LevelEventPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__LevelEventPacket_H__

//package net.minecraft.network.packet;

#include "../Packet.h"

class LevelEventPacket : public Packet
{
public:
    LevelEventPacket() = default;

    LevelEventPacket(int eventId, int x, int y, int z, int data)
        : eventId(static_cast<short>(eventId)),
          x(static_cast<short>(x)),
          y(static_cast<short>(y)),
          z(static_cast<short>(z)),
          data(data) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_LEVELEVENT));
        bitStream->Write(eventId);
        bitStream->Write(x);
        bitStream->Write(y);
        bitStream->Write(z);
        bitStream->Write(data);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(eventId);
        bitStream->Read(x);
        bitStream->Read(y);
        bitStream->Read(z);
        bitStream->Read(data);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (LevelEventPacket*)this);
    }

    short eventId = 0;
    short x = 0, y = 0, z = 0;
    int data = 0;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__LevelEventPacket_H__*/
