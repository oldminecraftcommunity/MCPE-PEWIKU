#ifndef NET_MINECRAFT_NETWORK_PACKET__ContainerSetSlotPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__ContainerSetSlotPacket_H__

//package net.minecraft.network.packet;

#include "../Packet.h"
#include "../../world/item/ItemInstance.h"

// Note: This can be seen as "ContainerWantSetSlotPacket" when sent from
//       client to server. Currently, the client handles side-effects relating
//       to it's own inventory, regardless of the success of the operation.
class ContainerSetSlotPacket : public Packet
{
public:
    static constexpr char SETTYPE_SET = 0;
    static constexpr char SETTYPE_ADD = 1;
    //static const int SETTYPE_SUB = 2;
    static constexpr char SETTYPE_TAKE = 5;

    ContainerSetSlotPacket() = default;

    //@todo: pointer parameter?
    ContainerSetSlotPacket(int containerId, int slot, const ItemInstance& item)
        : Packet(RELIABLE_ORDERED),
          setType(SETTYPE_SET),
          containerId(static_cast<unsigned char>(containerId)),
          slot(static_cast<short>(slot)),
          item(item)
    // item(item? *item : ItemInstance())
    {}
    ContainerSetSlotPacket(char setType, int containerId, int slot, const ItemInstance& item)
        : Packet(RELIABLE_ORDERED),
          setType(setType),
          containerId(static_cast<unsigned char>(containerId)),
          slot(static_cast<short>(slot)),
          item(item)
    // item(item? *item : ItemInstance())
    {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_CONTAINERSETSLOT));
        bitStream->Write(containerId);
        bitStream->Write(slot);
        PacketUtil::writeItemInstance(item, bitStream);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(containerId);
        bitStream->Read(slot);
        item = PacketUtil::readItemInstance(bitStream);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (ContainerSetSlotPacket*)this);
    }

    unsigned char setType = 0;
    unsigned char containerId = 0;
    short slot = 0;
    ItemInstance item;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__ContainerSetSlotPacket_H__*/
