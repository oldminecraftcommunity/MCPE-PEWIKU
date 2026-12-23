#ifndef NET_MINECRAFT_NETWORK_PACKET__SetHealthPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__SetHealthPacket_H__

#include "../Packet.h"

//package net.minecraft.network.packet;

class SetHealthPacket : public Packet
{
public:
    static constexpr int HEALTH_MODIFY_OFFSET = -64;

    SetHealthPacket() = default;

    SetHealthPacket(int health) : Packet(RELIABLE_ORDERED), health(health) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_SETHEALTH));
        bitStream->Write((signed char)health);
    }

    void read(RakNet::BitStream* bitStream) override {
        signed char tmpHealth;
        bitStream->Read(tmpHealth);
        health = tmpHealth;
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (SetHealthPacket*)this);
    }

    int health = 0;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__SetHealthPacket_H__*/
