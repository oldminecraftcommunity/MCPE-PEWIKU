#ifndef NET_MINECRAFT_NETWORK_PACKET__EntityEventPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__EntityEventPacket_H__

//package net.minecraft.network.packet;

#include "../Packet.h"

class EntityEventPacket: public Packet {
public:
    EntityEventPacket() {}

    EntityEventPacket(int entityId, char eventId)
    :   Packet(RELIABLE_ORDERED),
        entityId(entityId),
        eventId(eventId)
    {}

	void write(RakNet::BitStream* bitStream)
	{
		bitStream->Write((RakNet::MessageID)(ID_USER_PACKET_ENUM + PACKET_ENTITYEVENT));
		bitStream->Write(entityId);
		bitStream->Write(eventId);
	}

	void read(RakNet::BitStream* bitStream)
	{
		bitStream->Read(entityId);
		bitStream->Read(eventId);
	}

	void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback)
	{
		callback->handle(source, (EntityEventPacket*)this);
	}

    int entityId = 0;
    unsigned char eventId = 0;

};

#endif /*NET_MINECRAFT_NETWORK_PACKET__EntityEventPacket_H__*/
