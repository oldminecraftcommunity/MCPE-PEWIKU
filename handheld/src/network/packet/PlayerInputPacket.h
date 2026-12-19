#ifndef NET_MINECRAFT_NETWORK_PACKET__PlayerInputPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__PlayerInputPacket_H__

#include "../Packet.h"

// How a riding guest steers. Not handled: there is nothing to ride
class PlayerInputPacket : public Packet
{
public:
	float moveStrafe = 0;
	float moveForward = 0;
	bool isJumping;
	bool isSneaking;

	PlayerInputPacket()
	:	isJumping(false),
		isSneaking(false)
	{
	}

	PlayerInputPacket(float moveStrafe, float moveForward, bool isJumping, bool isSneaking)
	:	moveStrafe(moveStrafe),
		moveForward(moveForward),
		isJumping(isJumping),
		isSneaking(isSneaking)
	{
	}

	void write(RakNet::BitStream* bitStream)
	{
		bitStream->Write((RakNet::MessageID)(ID_USER_PACKET_ENUM + PACKET_PLAYERINPUT));
		bitStream->Write(moveStrafe);
		bitStream->Write(moveForward);
		bitStream->Write(isJumping);
		bitStream->Write(isSneaking);
	}

	void read(RakNet::BitStream* bitStream)
	{
		bitStream->Read(moveStrafe);
		bitStream->Read(moveForward);
		bitStream->Read(isJumping);
		bitStream->Read(isSneaking);
	}

	void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback)
	{
		callback->handle(source, (PlayerInputPacket*)this);
	}
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__PlayerInputPacket_H__*/
