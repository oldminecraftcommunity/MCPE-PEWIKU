#pragma once

#include "../DisconnectReason.h"
#include "../Packet.h"

// The last words of the host to a guest of Pewiku, right before it closes the connection
class DisconnectReasonPacket : public Packet
{
public:
    DisconnectReasonPacket() : Packet(RELIABLE_ORDERED) {}
    explicit DisconnectReasonPacket(DisconnectReason reason) : Packet(RELIABLE_ORDERED), reason(reason) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_DISCONNECTREASON));
        bitStream->Write(static_cast<unsigned char>(reason));
    }

    void read(RakNet::BitStream* bitStream) override {
        unsigned char number = 0;
        bitStream->Read(number);
        reason = static_cast<DisconnectReason>(number);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, this);
    }

    DisconnectReason reason = DisconnectReason::Kicked;
};
