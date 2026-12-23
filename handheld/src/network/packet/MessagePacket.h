#ifndef NET_MINECRAFT_NETWORK_PACKET__MessagePacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__MessagePacket_H__

#include "../Packet.h"
#include <string>

// A chat message. From a guest to the host and from the host to all guests
class MessagePacket : public Packet
{
public:
    // The player who says it, empty for a message of the game
    RakNet::RakString source;
    RakNet::RakString message;

    MessagePacket() { reliability = RELIABLE_ORDERED; }

    // The other constructor of RakString takes a printf format
    MessagePacket(const std::string& source, const std::string& message)
        : source(RakNet::RakString::NonVariadic(source.c_str())),
          message(RakNet::RakString::NonVariadic(message.c_str())) {
        reliability = RELIABLE_ORDERED;
    }

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_MESSAGE));
        bitStream->Write(source);
        bitStream->Write(message);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(source);
        bitStream->Read(message);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (MessagePacket*)this);
    }
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__MessagePacket_H__*/
