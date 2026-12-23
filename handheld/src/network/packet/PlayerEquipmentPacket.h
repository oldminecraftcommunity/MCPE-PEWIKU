#ifndef NET_MINECRAFT_NETWORK_PACKET__PlayerEquipmentPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__PlayerEquipmentPacket_H__

#include "../Packet.h"
#include "../../world/item/ItemInstance.h"

class PlayerEquipmentPacket : public Packet
{
public:
    int entityId = 0;
    unsigned short itemId = 0;
    unsigned short itemAuxValue = 0;
    // The inventory slot of the item, NO_SLOT for an empty hand
    unsigned char slot = 0;

    static constexpr int NO_SLOT = 255;

    PlayerEquipmentPacket() = default;

    PlayerEquipmentPacket(int entityId, int itemId, int data, int slot)
        : Packet(RELIABLE_ORDERED),
          entityId(entityId),
          itemId(static_cast<unsigned short>(itemId)),
          itemAuxValue(static_cast<unsigned short>(data)),
          slot(static_cast<unsigned char>(slot < 0 ? NO_SLOT : slot)) {}

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_PLAYEREQUIPMENT));

        bitStream->Write(entityId);
        bitStream->Write(itemId);
        bitStream->Write(itemAuxValue);
        bitStream->Write(slot);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(entityId);
        bitStream->Read(itemId);
        bitStream->Read(itemAuxValue);
        bitStream->Read(slot);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (PlayerEquipmentPacket*)this);
    }

    // The count is not sent, the player may eat many before the next packet
    ItemInstance getItem() const { return PacketUtil::makeItemInstance(itemId, 63, itemAuxValue); }
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__PlayerEquipmentPacket_H__*/
