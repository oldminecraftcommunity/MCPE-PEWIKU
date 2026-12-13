#ifndef NET_MINECRAFT_NETWORK_PACKET__ContainerOpenPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__ContainerOpenPacket_H__

//package net.minecraft.network.packet;

#include "../Packet.h"

class ContainerOpenPacket: public Packet
{
public:
    ContainerOpenPacket() {
    }

    ContainerOpenPacket(int containerId, int type, int size, int x, int y, int z)
    :   Packet(RELIABLE_ORDERED),
        containerId(containerId),
        type(type),
        size(size),
        x(x),
        y(y),
        z(z)
    {
    }

    void write(RakNet::BitStream* bitStream) {
		bitStream->Write((RakNet::MessageID)(ID_USER_PACKET_ENUM + PACKET_CONTAINEROPEN));
        bitStream->Write(containerId);
        bitStream->Write(type);
        bitStream->Write(size);
        bitStream->Write(x);
        bitStream->Write(y);
        bitStream->Write(z);
    }

	void read(RakNet::BitStream* bitStream) {
        bitStream->Read(containerId);
        bitStream->Read(type);
        bitStream->Read(size);
        bitStream->Read(x);
        bitStream->Read(y);
        bitStream->Read(z);
    }

	void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) {
		callback->handle(source, (ContainerOpenPacket*)this);
	}

    unsigned char containerId;
    unsigned char type;
    unsigned char size;
    int x, y, z;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__ContainerOpenPacket_H__*/
