#ifndef NET_MINECRAFT_NETWORK_PACKET__EntityDataPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__EntityDataPacket_H__

#include "../Packet.h"
#include "../../nbt/CompoundTag.h"
#include "../../util/RakDataIO.h"

// The saved data of a tile entity: the text of a sign, the pair of a chest
class EntityDataPacket: public Packet
{
public:
	// More than a tile entity needs. Nothing limits the nesting of tags, and a big packet could overflow the stack
	static constexpr int MAX_DATA_BYTES = 1024;

	int x = 0, y = 0, z = 0;
	// Empty when the packet is broken or too big
	CompoundTag data;

	EntityDataPacket() = default;

	EntityDataPacket(int x, int y, int z)
	:	Packet(RELIABLE_ORDERED),
		x(x),
		y(y),
		z(z)
	{
	}

	~EntityDataPacket() override {
		data.deleteChildren();
	}

	void write(RakNet::BitStream* bitStream) override
	{
		bitStream->Write(MinecraftPackets::getMessageId(PACKET_ENTITYDATA));
		bitStream->Write((short)x);
		bitStream->Write((unsigned char)y);
		bitStream->Write((short)z);
		RakDataOutput dos(*bitStream);
		Tag::writeNamedTag(&data, &dos);
	}

	void read(RakNet::BitStream* bitStream) override
	{
		short xx = 0, zz = 0;
		unsigned char yy = 0;
		bitStream->Read(xx);
		bitStream->Read(yy);
		bitStream->Read(zz);
		x = xx;
		y = yy;
		z = zz;

		RakDataInput dis(*bitStream);
		if (dis.bytesLeft() > MAX_DATA_BYTES || dis.readByte() != Tag::TAG_Compound) return;
		dis.readString(); // the name
		data.load(&dis);
	}

	void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override
	{
		callback->handle(source, (EntityDataPacket*)this);
	}
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__EntityDataPacket_H__*/
