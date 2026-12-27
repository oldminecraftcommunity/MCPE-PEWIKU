#pragma once

#include <utility>

#include "../Packet.h"
#include "../WorldInfo.h"

// From an operator to the host, which checks the right
class WorldRequestPacket : public Packet
{
public:
    WorldRequestPacket() : Packet(RELIABLE_ORDERED) {}
    explicit WorldRequestPacket(WorldRequest request) : Packet(RELIABLE_ORDERED), request(std::move(request)) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_WORLDREQUEST));
        bitStream->Write(static_cast<unsigned char>(request.kind));
        bitStream->Write(request.id);
        bitStream->Write(request.value);
        PacketUtil::writeText(request.text, bitStream);
    }

    void read(RakNet::BitStream* bitStream) override {
        unsigned char kind = 0;
        bitStream->Read(kind);
        bitStream->Read(request.id);
        bitStream->Read(request.value);
        request.kind = static_cast<WorldRequest::Kind>(kind);
        request.text = PacketUtil::readText(bitStream);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, this);
    }

    WorldRequest request;
};
