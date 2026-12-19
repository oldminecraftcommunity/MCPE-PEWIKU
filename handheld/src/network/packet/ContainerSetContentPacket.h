#ifndef NET_MINECRAFT_NETWORK_PACKET__ContainerSetContentPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__ContainerSetContentPacket_H__

//package net.minecraft.network.packet;

#include "../Packet.h"

class ContainerSetContentPacket: public Packet
{
public:
    ContainerSetContentPacket() {
    }

    ContainerSetContentPacket(int containerId, const std::vector<ItemInstance>& newItems)
    :   Packet(RELIABLE_ORDERED),
        containerId(containerId),
        items(newItems.begin(), newItems.end())
    {
    }

    void write(RakNet::BitStream* bitStream) {
		bitStream->Write((RakNet::MessageID)(ID_USER_PACKET_ENUM + PACKET_CONTAINERSETCONTENT));
        bitStream->Write(containerId);
        bitStream->Write((short)items.size());
        for (unsigned int i = 0; i < items.size(); ++i)
    		PacketUtil::writeItemInstance(items[i], bitStream);
        bitStream->Write((short)hotbar.size());
        for (int slot : hotbar)
            bitStream->Write(slot);
    }

	void read(RakNet::BitStream* bitStream) {
        bitStream->Read(containerId);
        short numItems = 0;
        bitStream->Read(numItems);
        const int itemCount = PacketUtil::countThatFits(numItems, bitStream, PacketUtil::ItemBytes);
        for (int i = 0; i < itemCount; ++i)
            items.push_back( PacketUtil::readItemInstance(bitStream) );
        short hotbarSize = 0;
        bitStream->Read(hotbarSize);
        for (int i = 0; i < hotbarSize; ++i) {
            int slot = -1;
            if (!bitStream->Read(slot)) break;
            hotbar.push_back(slot);
        }
    }

	void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) {
		callback->handle(source, (ContainerSetContentPacket*)this);
	}

    unsigned char containerId = 0;
    std::vector<ItemInstance> items;
    // The inventory slots of the hotbar, only for the inventory of a player
    std::vector<int> hotbar;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__ContainerSetContentPacket_H__*/
