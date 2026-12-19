#ifndef NET_MINECRAFT_NETWORK_PACKET__SetEntityLinkPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__SetEntityLinkPacket_H__

#include "../Packet.h"

// Who rides whom. Not handled: there is nothing to ride
class SetEntityLinkPacket : public Packet
{
public:
	static const int RIDING = 0;

	int riderId = 0;
	// 0 when the rider gets off
	int riddenId = 0;
	int type = 0;

	SetEntityLinkPacket()
	:	Packet(RELIABLE_ORDERED)
	{
	}

	SetEntityLinkPacket(int type, int riderId, int riddenId)
	:	Packet(RELIABLE_ORDERED),
		riderId(riderId),
		riddenId(riddenId),
		type(type)
	{
	}

	void write(RakNet::BitStream* bitStream)
	{
		bitStream->Write((RakNet::MessageID)(ID_USER_PACKET_ENUM + PACKET_SETENTITYLINK));
		bitStream->Write(riderId);
		bitStream->Write(riddenId);
		bitStream->Write(type);
	}

	void read(RakNet::BitStream* bitStream)
	{
		bitStream->Read(riderId);
		bitStream->Read(riddenId);
		bitStream->Read(type);
	}

	void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback)
	{
		callback->handle(source, (SetEntityLinkPacket*)this);
	}
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__SetEntityLinkPacket_H__*/
