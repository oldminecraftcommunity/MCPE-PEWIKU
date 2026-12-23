#ifndef NET_MINECRAFT_NETWORK_PACKET__ContainerSetDataPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__ContainerSetDataPacket_H__

//package net.minecraft.network.packet;

#include "../Packet.h"

class ContainerSetDataPacket : public Packet
{
public:
    ContainerSetDataPacket() = default;

    ContainerSetDataPacket(int containerId, int id, int value)
        : Packet(RELIABLE_ORDERED),
          id(static_cast<short>(id)),
          value(static_cast<short>(value)),
          containerId(static_cast<unsigned char>(containerId)) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_CONTAINERSETDATA));
        bitStream->Write(containerId);
        bitStream->Write(id);
        bitStream->Write(value);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(containerId);
        bitStream->Read(id);
        bitStream->Read(value);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (ContainerSetDataPacket*)this);
    }

    short id = 0;
    short value = 0;
    unsigned char containerId = 0;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__ContainerSetDataPacket_H__*/
