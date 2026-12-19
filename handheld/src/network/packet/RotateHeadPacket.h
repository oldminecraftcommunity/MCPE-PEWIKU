#ifndef NET_MINECRAFT_NETWORK_PACKET__RotateHeadPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__RotateHeadPacket_H__

#include "../Packet.h"

// Not handled: the head of a mob does not turn separately from the body
class RotateHeadPacket : public Packet
{
public:
	int entityId = 0;
	signed char yHeadRot = 0;

	RotateHeadPacket()
	{
	}

	RotateHeadPacket(int entityId, float yHeadRot)
	:	entityId(entityId),
		yHeadRot(PacketUtil::Rot_degreesToChar(yHeadRot))
	{
	}

	void write(RakNet::BitStream* bitStream)
	{
		bitStream->Write((RakNet::MessageID)(ID_USER_PACKET_ENUM + PACKET_ROTATEHEAD));
		bitStream->Write(entityId);
		bitStream->Write(yHeadRot);
	}

	void read(RakNet::BitStream* bitStream)
	{
		bitStream->Read(entityId);
		bitStream->Read(yHeadRot);
	}

	void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback)
	{
		callback->handle(source, (RotateHeadPacket*)this);
	}
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__RotateHeadPacket_H__*/
