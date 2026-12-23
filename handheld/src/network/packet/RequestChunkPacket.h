#ifndef NET_MINECRAFT_NETWORK_PACKET__RequestChunkPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__RequestChunkPacket_H__

#include "../Packet.h"

class RequestChunkPacket : public Packet
{
public:
    int x = 0, z = 0;

    RequestChunkPacket() = default;

    RequestChunkPacket(int _x, int _z) {
        x = _x;
        z = _z;
    }

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_REQUESTCHUNK));

        bitStream->Write(x);
        bitStream->Write(z);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(x);
        bitStream->Read(z);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (RequestChunkPacket*)this);
    }
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__RequestChunkPacket_H__*/
