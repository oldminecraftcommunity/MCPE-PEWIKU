#ifndef NET_MINECRAFT_NETWORK_PACKET__PlaceBlockPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__PlaceBlockPacket_H__

#include "../Packet.h"

class PlaceBlockPacket : public Packet
{
public:
    // the id of the player who is placing the block, used to animate the player
    int entityId = 0;
    int x = 0, z = 0;
    unsigned char y = 0, facing = 0, blockId = 0, blockData = 0;

    PlaceBlockPacket() = default;

    PlaceBlockPacket(int entityId, int x, int y, int z, int facing, int blockId, int blockData)
        : entityId(entityId),
          x(x),
          z(z),
          y((unsigned char)(y & 0xff)),
          facing((unsigned char)(facing & 0xff)),
          blockId((unsigned char)(blockId & 0xff)),
          blockData((unsigned char)(blockData & 0xff)) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_PLACEBLOCK));

        bitStream->Write(entityId);
        bitStream->Write(x);
        bitStream->Write(z);
        bitStream->Write(y);
        bitStream->Write(facing);
        bitStream->Write(blockId);
        bitStream->Write(blockData);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(entityId);
        bitStream->Read(x);
        bitStream->Read(z);
        bitStream->Read(y);
        bitStream->Read(facing);
        bitStream->Read(blockId);
        bitStream->Read(blockData);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (PlaceBlockPacket*)this);
    }
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__PlaceBlockPacket_H__*/
