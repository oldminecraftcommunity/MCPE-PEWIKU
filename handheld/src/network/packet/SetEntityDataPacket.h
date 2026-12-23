#ifndef NET_MINECRAFT_NETWORK_PACKET__SetEntityDataPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__SetEntityDataPacket_H__

//package net.minecraft.network.packet;

#include "../Packet.h"

#include "../../world/entity/SynchedEntityData.h"
#include "../../util/RakDataIO.h"

class SetEntityDataPacket : public Packet
{
public:
    SetEntityDataPacket() : Packet(RELIABLE_ORDERED), deletePackedItems(false) {}

    SetEntityDataPacket(int id, SynchedEntityData& entityData)
        : Packet(RELIABLE_ORDERED), id(id), deletePackedItems(false), packedItems(entityData.packDirty()) {}

    ~SetEntityDataPacket() override {
        if (deletePackedItems)
            for (unsigned int i = 0; i < packedItems.size(); ++i)
                delete packedItems[i];
    }

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_SETENTITYDATA));
        bitStream->Write(id);

        RakDataOutput dos(*bitStream);
        SynchedEntityData::pack(&packedItems, &dos);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(id);

        RakDataInput dis(*bitStream);
        packedItems = SynchedEntityData::unpack(&dis);
        deletePackedItems = true;
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (SetEntityDataPacket*)this);
    }

    SynchedEntityData::DataList& getUnpackedData() { return packedItems; }

public:
    int id = 0;

private:
    bool deletePackedItems;
    SynchedEntityData::DataList packedItems;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__SetEntityDataPacket_H__*/
