#ifndef NET_MINECRAFT_NETWORK_PACKET__AddPlayerPacket_H__
#define NET_MINECRAFT_NETWORK_PACKET__AddPlayerPacket_H__

#include "../Packet.h"
#include "../../world/entity/player/Player.h"
#include "../../world/entity/player/Inventory.h"

class AddPlayerPacket : public Packet
{
public:
    AddPlayerPacket() : Packet(RELIABLE_ORDERED), _entityData(nullptr) {}

    AddPlayerPacket(const Player* p)
        : Packet(RELIABLE_ORDERED),
          owner(p->owner),
          name(RakNet::RakString::NonVariadic(p->name.c_str())),
          entityId(p->entityId),
          x(p->x),
          y(p->y - p->heightOffset),
          z(p->z),
          xRot(p->xRot),
          yRot(p->yRot),
          carriedItemId(0),
          carriedItemAuxValue(0),
          _entityData(p->getEntityData()) {
        if (ItemInstance* item = p->inventory->getSelected()) {
            carriedItemId = static_cast<short>(item->id);
            carriedItemAuxValue = static_cast<short>(item->getAuxValue());
        }
    }

    ~AddPlayerPacket() override {
        for (unsigned int i = 0; i < unpack.size(); ++i)
            delete unpack[i];
    }

    void write(RakNet::BitStream* bitStream) override {
        bitStream->Write(MinecraftPackets::getMessageId(PACKET_ADDPLAYER));

        bitStream->Write(owner);
        bitStream->Write(name);
        bitStream->Write(entityId);
        bitStream->Write(x);
        bitStream->Write(y);
        bitStream->Write(z);
        bitStream->Write(PacketUtil::Rot_degreesToChar(yRot));
        bitStream->Write(PacketUtil::Rot_degreesToChar(xRot));
        bitStream->Write(carriedItemId);
        bitStream->Write(carriedItemAuxValue);
        RakDataOutput dos(*bitStream);
        _entityData->packAll(&dos);
    }

    void read(RakNet::BitStream* bitStream) override {
        bitStream->Read(owner);
        bitStream->Read(name);
        bitStream->Read(entityId);
        bitStream->Read(x);
        bitStream->Read(y);
        bitStream->Read(z);
        char rx, ry;
        bitStream->Read(ry);
        bitStream->Read(rx);
        bitStream->Read(carriedItemId);
        bitStream->Read(carriedItemAuxValue);
        RakDataInput dis(*bitStream);
        unpack = SynchedEntityData::unpack(&dis);
        yRot = PacketUtil::Rot_charToDegrees(ry);
        xRot = PacketUtil::Rot_charToDegrees(rx);
    }

    void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) override {
        callback->handle(source, (AddPlayerPacket*)this);
    }

    ItemInstance getCarriedItem() const {
        return PacketUtil::makeItemInstance(carriedItemId, 1, carriedItemAuxValue);
    }

    RakNet::RakNetGUID owner;
    RakNet::RakString name;
    int entityId = 0;
    float x = 0, y = 0, z = 0;
    float xRot = 0, yRot = 0;
    short carriedItemId = 0;
    short carriedItemAuxValue = 0;
    SynchedEntityData::DataList unpack;

private:
    const SynchedEntityData* _entityData;
};

#endif /*NET_MINECRAFT_NETWORK_PACKET__AddPlayerPacket_H__*/
