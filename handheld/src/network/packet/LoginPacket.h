#ifndef NET_MINECRAFT_NETWORK_PACKET__LoginPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__LoginPacket_H__

#include "../Packet.h"
#include <string>

class LoginPacket : public Packet
{
public:
    RakNet::RakString clientName;
    int clientNetworkVersion;
    int clientNetworkLowestSupportedVersion;
    // ClientId of the guest
    int clientId;
    // Not used: the Realms session
    RakNet::RakString realmsData;

    LoginPacket() : clientNetworkVersion(-1), clientNetworkLowestSupportedVersion(-1), clientId(0) {}

    LoginPacket(const std::string& clientName, int clientVersion, int clientId)
        : clientName(RakNet::RakString::NonVariadic(clientName.c_str())),
          clientNetworkVersion(clientVersion),
          clientNetworkLowestSupportedVersion(clientVersion),
          clientId(clientId) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_LOGIN));
        bitStream->Write(clientName);
        bitStream->Write(clientNetworkVersion);
        bitStream->Write(clientNetworkLowestSupportedVersion);
        bitStream->Write(clientId);
        bitStream->Write(realmsData);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(clientName);
        // First versions didn't send the client version
        //LOGI("unread: {}\n", bitStream->GetNumberOfUnreadBits());
        if (bitStream->GetNumberOfUnreadBits() > 0) {
            bitStream->Read(clientNetworkVersion);
            bitStream->Read(clientNetworkLowestSupportedVersion);
        }
        // Versions before 0.8 end here
        if (bitStream->GetNumberOfUnreadBits() > 0) {
            bitStream->Read(clientId);
            bitStream->Read(realmsData);
        }
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (LoginPacket*)this);
    }
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__LoginPacket_H__*/
