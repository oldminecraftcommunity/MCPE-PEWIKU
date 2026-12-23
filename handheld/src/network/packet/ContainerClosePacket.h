#ifndef NET_MINECRAFT_NETWORK_PACKET__ContainerClosePacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__ContainerClosePacket_H__

//package net.minecraft.network.packet;

#include "../Packet.h"

class ContainerClosePacket : public Packet
{
public:
    ContainerClosePacket() = default;

    ContainerClosePacket(int containerId)
        : Packet(RELIABLE_ORDERED), containerId(static_cast<unsigned char>(containerId)) {}

    void read(RakNet::BitStream* bitStream) override { bitStream->Read(containerId); }

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_CONTAINERCLOSE));
        bitStream->Write(containerId);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (ContainerClosePacket*)this);
    }

    unsigned char containerId = 0;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__ContainerClosePacket_H__*/
