#ifndef NET_MINECRAFT_NETWORK_PACKET__TakeItemEntityPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__TakeItemEntityPacket_H__

//package net.minecraft.network.packet;

#include "../Packet.h"

class TakeItemEntityPacket : public Packet
{
public:
    TakeItemEntityPacket() : Packet(RELIABLE_ORDERED) {}

    TakeItemEntityPacket(int itemId, int playerId) : Packet(RELIABLE_ORDERED), itemId(itemId), playerId(playerId) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_TAKEITEMENTITY));
        bitStream->Write(itemId);
        bitStream->Write(playerId);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(itemId);
        bitStream->Read(playerId);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (TakeItemEntityPacket*)this);
    }

    int itemId = 0;
    int playerId = 0;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__TakeItemEntityPacket_H__*/
