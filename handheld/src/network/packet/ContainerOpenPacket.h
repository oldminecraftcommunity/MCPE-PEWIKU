#ifndef NET_MINECRAFT_NETWORK_PACKET__ContainerOpenPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__ContainerOpenPacket_H__

//package net.minecraft.network.packet;

#include "../Packet.h"

class ContainerOpenPacket : public Packet
{
public:
    ContainerOpenPacket() = default;

    ContainerOpenPacket(int containerId, int type, int size, int x, int y, int z)
        : Packet(RELIABLE_ORDERED),
          containerId(static_cast<unsigned char>(containerId)),
          type(static_cast<unsigned char>(type)),
          size(static_cast<unsigned char>(size)),
          x(x),
          y(y),
          z(z) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_CONTAINEROPEN));
        bitStream->Write(containerId);
        bitStream->Write(type);
        bitStream->Write(size);
        bitStream->Write(x);
        bitStream->Write(y);
        bitStream->Write(z);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(containerId);
        bitStream->Read(type);
        bitStream->Read(size);
        bitStream->Read(x);
        bitStream->Read(y);
        bitStream->Read(z);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (ContainerOpenPacket*)this);
    }

    unsigned char containerId = 0;
    unsigned char type = 0;
    unsigned char size = 0;
    int x = 0, y = 0, z = 0;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__ContainerOpenPacket_H__*/
