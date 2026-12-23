#ifndef NET_MINECRAFT_NETWORK_PACKET__StartGamePacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__StartGamePacket_H__

#include "../Packet.h"

class StartGamePacket : public Packet
{
public:
    int levelSeed = 0;
    int levelGeneratorVersion = 0;
    int gameType = 0;

    int entityId = 0;
    float x = 0, y = 0, z = 0;

    StartGamePacket() = default;

    StartGamePacket(long seed, int levelGeneratorVersion, int gameType, int entityId, float x, float y, float z)
        : levelSeed((int)seed),
          levelGeneratorVersion(levelGeneratorVersion),
          gameType(gameType),
          entityId(entityId),
          x(x),
          y(y),
          z(z) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_STARTGAME));

        bitStream->Write(levelSeed);
        bitStream->Write(levelGeneratorVersion);
        bitStream->Write(gameType);
        bitStream->Write(entityId);
        bitStream->Write(x);
        bitStream->Write(y);
        bitStream->Write(z);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(levelSeed);
        bitStream->Read(levelGeneratorVersion);
        bitStream->Read(gameType);
        bitStream->Read(entityId);
        bitStream->Read(x);
        bitStream->Read(y);
        bitStream->Read(z);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (StartGamePacket*)this);
    }
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__StartGamePacket_H__*/
