#pragma once

#include "../Packet.h"
#include "../password/PasswordQuestion.h"

class PasswordAnswerPacket : public Packet
{
public:
    PasswordAnswerPacket() : Packet(RELIABLE_ORDERED) {}
    explicit PasswordAnswerPacket(const PasswordAnswer& answer) : Packet(RELIABLE_ORDERED), answer(answer) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_PASSWORDANSWER));
        bitStream->Write(static_cast<unsigned char>(answer.lock));
        PacketUtil::writeBytes(answer.nonce, bitStream);
        PacketUtil::writeBytes(answer.key, bitStream);
    }

    void read(RakNet::BitStream* bitStream) override {
        unsigned char lock = 0;
        bitStream->Read(lock);
        answer.lock = static_cast<PasswordLock>(lock);
        PacketUtil::readBytes(answer.nonce, bitStream);
        isWhole = PacketUtil::readBytes(answer.key, bitStream);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        if (isWhole) callback->handle(source, this);
    }

    PasswordAnswer answer;

private:
    bool isWhole = true;
};
