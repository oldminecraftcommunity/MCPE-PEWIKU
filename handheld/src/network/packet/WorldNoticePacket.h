#pragma once

#include <utility>

#include "../Packet.h"
#include "../WorldNotice.h"

// A line of the chat that a guest of Pewiku reads in its own language
class WorldNoticePacket : public Packet
{
public:
    WorldNoticePacket() : Packet(RELIABLE_ORDERED) {}
    explicit WorldNoticePacket(WorldNotice notice) : Packet(RELIABLE_ORDERED), notice(std::move(notice)) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_WORLDNOTICE));
        bitStream->Write(static_cast<unsigned char>(notice.kind));
        bitStream->Write(static_cast<unsigned char>(notice.id));
        bitStream->Write(static_cast<unsigned char>(notice.value));
        const int flags = (notice.isAboutReader ? AboutReader : 0) | (notice.isOwn ? Own : 0);
        bitStream->Write(static_cast<unsigned char>(flags));
        PacketUtil::writeText(notice.player, bitStream);
        PacketUtil::writeText(notice.author, bitStream);
        PacketUtil::writeText(notice.text, bitStream);
    }

    void read(RakNet::BitStream* bitStream) override {
        unsigned char kind = 0, id = 0, value = 0, flags = 0;
        bitStream->Read(kind);
        bitStream->Read(id);
        bitStream->Read(value);
        bitStream->Read(flags);
        notice.kind = static_cast<WorldNotice::Kind>(kind);
        notice.id = id;
        notice.value = value;
        notice.isAboutReader = (flags & AboutReader) != 0;
        notice.isOwn = (flags & Own) != 0;
        notice.player = PacketUtil::readText(bitStream);
        notice.author = PacketUtil::readText(bitStream);
        notice.text = PacketUtil::readText(bitStream);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, this);
    }

    WorldNotice notice;

private:
    static constexpr int AboutReader = 1, Own = 2;
};
