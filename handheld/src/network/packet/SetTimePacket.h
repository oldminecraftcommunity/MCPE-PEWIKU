#ifndef NET_MINECRAFT_NETWORK_PACKET__SetTimePacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__SetTimePacket_H__

//package net.minecraft.network.packet;

#include "../Packet.h"
#include "../../world/level/storage/LevelData.h"

class SetTimePacket : public Packet
{
public:
    SetTimePacket() = default;

    SetTimePacket(const LevelData& level, long time)
        : time(level.getStopTime() < 0 ? (int)time : level.getStopTime()), dayCycleActive(level.getStopTime() < 0) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_SETTIME));
        bitStream->Write(time);
        bitStream->Write(dayCycleActive);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(time);
        bitStream->Read(dayCycleActive);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (SetTimePacket*)this);
    }

    int time = 0;
    bool dayCycleActive = true;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__SetTimePacket_H__*/
