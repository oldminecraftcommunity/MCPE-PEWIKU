#ifndef NET_MINECRAFT_NETWORK_PACKET__SetTimePacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__SetTimePacket_H__

//package net.minecraft.network.packet;

#include "../Packet.h"
#include "../../world/level/storage/LevelData.h"

class SetTimePacket: public Packet {
public:
    SetTimePacket() {
    }

    SetTimePacket(const LevelData& level, long time)
	:	time(level.getStopTime() < 0 ? time : level.getStopTime()),
		dayCycleActive(level.getStopTime() < 0)
	{}

	void write(RakNet::BitStream* bitStream)
	{
		bitStream->Write((RakNet::MessageID)(ID_USER_PACKET_ENUM + PACKET_SETTIME));
		bitStream->Write(time);
		bitStream->Write(dayCycleActive);
	}

	void read(RakNet::BitStream* bitStream)
	{
		bitStream->Read(time);
		// Older servers don't send it
		if (!bitStream->Read(dayCycleActive))
			dayCycleActive = true;
	}

	void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback)
	{
		callback->handle(source, (SetTimePacket*)this);
	}
	
	long time;
	bool dayCycleActive = true;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__SetTimePacket_H__*/
