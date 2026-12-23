#ifndef NET_MINECRAFT_NETWORK_PACKET__ChatPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__ChatPacket_H__

#include "../Packet.h"
#include "../../SharedConstants.h"
#include "../../util/StringUtils.h"

// From the host: the key of a translated message. The chat of the players is MessagePacket.
class ChatPacket : public Packet
{
public:
    ChatPacket() { reliability = RELIABLE_ORDERED; }

    ChatPacket(const std::string& message, bool isSystem = true)
        : message(Util::utf8Cut(message, SharedConstants::MaxChatLength)), isSystem(isSystem) {
        reliability = RELIABLE_ORDERED;
    }

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_CHAT));
        bitStream->Write(message.c_str());
    }

    void read(RakNet::BitStream* bitStream) override {
        // Reading into a char array does not check its size
        RakNet::RakString text;
        bitStream->Read(text);
        message = text.C_String();
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (ChatPacket*)this);
    }

    std::string message;
    bool isSystem = true;
};

#endif /* NET_MINECRAFT_NETWORK_PACKET__ChatPacket_H__ */
