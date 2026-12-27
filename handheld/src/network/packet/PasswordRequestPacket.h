#pragma once

#include "../Packet.h"
#include "../password/PasswordQuestion.h"

// The host asks a guest of Pewiku for a password: at the entry, or when the guest becomes an operator
class PasswordRequestPacket : public Packet
{
public:
    PasswordRequestPacket() : Packet(RELIABLE_ORDERED) {}
    explicit PasswordRequestPacket(const PasswordQuestion& question) : Packet(RELIABLE_ORDERED), question(question) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_PASSWORDREQUEST));
        bitStream->Write(static_cast<unsigned char>(question.lock));
        bitStream->Write(static_cast<unsigned char>((question.isNew ? New : 0) | (question.isRepeated ? Repeated : 0)));
        bitStream->Write(question.iterations);
        PacketUtil::writeBytes(question.salt, bitStream);
        PacketUtil::writeBytes(question.nonce, bitStream);
    }

    void read(RakNet::BitStream* bitStream) override {
        unsigned char lock = 0, flags = 0;
        bitStream->Read(lock);
        bitStream->Read(flags);
        question.lock = static_cast<PasswordLock>(lock);
        question.isNew = (flags & New) != 0;
        question.isRepeated = (flags & Repeated) != 0;
        question.iterations = 0;
        bitStream->Read(question.iterations);
        PacketUtil::readBytes(question.salt, bitStream);
        isWhole = PacketUtil::readBytes(question.nonce, bitStream) &&
                  lock <= static_cast<int>(PasswordLock::Operator) && question.iterations > 0 &&
                  question.iterations <= PasswordMark::MaxIterations;
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        if (isWhole) callback->handle(source, this);
    }

    PasswordQuestion question;

private:
    static constexpr unsigned char New = 1;
    static constexpr unsigned char Repeated = 2;

    bool isWhole = true;
};
