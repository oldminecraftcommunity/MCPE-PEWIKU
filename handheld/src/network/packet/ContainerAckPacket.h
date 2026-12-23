#ifndef NET_MINECRAFT_NETWORK_PACKET__ContainerAckPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__ContainerAckPacket_H__

//package net.minecraft.network.packet;

#include "../Packet.h"

class ContainerAckPacket : public Packet
{
public:
    ContainerAckPacket() = default;

    ContainerAckPacket(int containerId, short uid, bool accepted)
        : uid(uid), containerId(static_cast<unsigned char>(containerId)), accepted(accepted) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_CONTAINERACK));
        bitStream->Write(containerId);
        bitStream->Write(uid);
        bitStream->Write(accepted);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(containerId);
        bitStream->Read(uid);
        bitStream->Read(accepted);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (ContainerAckPacket*)this);
    }

    short uid = 0;
    unsigned char containerId = 0;
    bool accepted = false;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__ContainerAckPacket_H__*/
