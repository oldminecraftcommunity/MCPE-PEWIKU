#pragma once

#include <utility>

#include "../Packet.h"
#include "../WorldInfo.h"

// Goes to each guest of Pewiku at the entry and after every change of the world or its players
class WorldInfoPacket : public Packet
{
public:
    WorldInfoPacket() : Packet(RELIABLE_ORDERED) {}
    explicit WorldInfoPacket(WorldInfo info) : Packet(RELIABLE_ORDERED), info(std::move(info)) {}

    void write(RakNet::BitStream* bitStream) override;
    void read(RakNet::BitStream* bitStream) override;

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, this);
    }

    WorldInfo info;
};
