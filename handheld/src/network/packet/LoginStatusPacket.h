#ifndef NET_MINECRAFT_NETWORK_PACKET__LoginStatusPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__LoginStatusPacket_H__

#include "../Packet.h"

namespace LoginStatus {
const int Success = 0;
const int Failed_ClientOld = 1;
const int Failed_ServerOld = 2;
} // namespace LoginStatus

class LoginStatusPacket : public Packet
{
public:
    LoginStatusPacket() = default;
    LoginStatusPacket(int status) : Packet(RELIABLE_ORDERED), status(status) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_LOGINSTATUS));
        bitStream->Write(status);
    }

    void read(RakNet::BitStream* bitStream) override { bitStream->Read(status); }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (LoginStatusPacket*)this);
    }

    int status = 0;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__LoginStatusPacket_H__*/
