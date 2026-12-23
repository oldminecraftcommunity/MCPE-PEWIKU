#ifndef NET_MINECRAFT_NETWORK_PACKET__UpdateBlockPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__UpdateBlockPacket_H__

#include "../Packet.h"

class UpdateBlockPacket : public Packet
{
public:
    int x = 0, z = 0;
    unsigned char y = 0;
    unsigned char blockId = 0;
    unsigned char blockData = 0;

    UpdateBlockPacket() = default;

    UpdateBlockPacket(int _x, int _y, int _z, int _blockId, int _blockData) : Packet(RELIABLE_ORDERED) {
        x = _x;
        y = (unsigned char)(_y & 0xff);
        z = _z;
        blockId = (unsigned char)(_blockId & 0xff);
        blockData = (unsigned char)(_blockData & 0xff);
    }

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_UPDATEBLOCK));

        bitStream->Write(x);
        bitStream->Write(z);
        bitStream->Write(y);
        bitStream->Write(blockId);
        bitStream->Write(blockData);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(x);
        bitStream->Read(z);
        bitStream->Read(y);
        bitStream->Read(blockId);
        bitStream->Read(blockData);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (UpdateBlockPacket*)this);
    }
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__UpdateBlockPacket_H__*/
