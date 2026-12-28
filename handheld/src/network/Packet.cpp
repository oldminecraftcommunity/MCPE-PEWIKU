
#include "Packet.h"
#include "../world/item/Item.h"
#include "../world/level/chunk/LevelChunk.h"

#include "packet/PacketInclude.h"

Packet::Packet(PacketReliability reliability, char channel)
    : priority(HIGH_PRIORITY), reliability(reliability), channel(channel) {}

Packet* MinecraftPackets::createPacket(int id) {
    Packet* packet = nullptr;

    switch (id - ID_USER_PACKET_ENUM) {
    default: break;

    case PACKET_LOGIN: packet = new LoginPacket(); break;
    case PACKET_LOGINSTATUS: packet = new LoginStatusPacket(); break;
    case PACKET_READY: packet = new ReadyPacket(); break;
    case PACKET_SETTIME: packet = new SetTimePacket(); break;
    case PACKET_MESSAGE: packet = new MessagePacket(); break;
    case PACKET_STARTGAME: packet = new StartGamePacket(); break;
    case PACKET_ADDENTITY: packet = new AddEntityPacket(); break;
    case PACKET_ADDITEMENTITY: packet = new AddItemEntityPacket(); break;
    case PACKET_TAKEITEMENTITY: packet = new TakeItemEntityPacket(); break;
    case PACKET_ADDMOB: packet = new AddMobPacket(); break;
    case PACKET_ADDPLAYER: packet = new AddPlayerPacket(); break;
    case PACKET_REMOVEPLAYER: packet = new RemovePlayerPacket(); break;
    case PACKET_MOVEENTITY: packet = new MoveEntityPacket(); break;
    case PACKET_MOVEENTITY_POSROT: packet = new MoveEntityPacket_PosRot(); break;
    case PACKET_MOVEPLAYER: packet = new MovePlayerPacket(); break;
    case PACKET_RESPAWN: packet = new RespawnPacket(); break;
    case PACKET_REMOVEENTITY: packet = new RemoveEntityPacket(); break;
    case PACKET_PLACEBLOCK: packet = new PlaceBlockPacket(); break;
    case PACKET_REMOVEBLOCK: packet = new RemoveBlockPacket(); break;
    case PACKET_UPDATEBLOCK: packet = new UpdateBlockPacket(); break;
    case PACKET_EXPLODE: packet = new ExplodePacket(); break;
    case PACKET_LEVELEVENT: packet = new LevelEventPacket(); break;
    case PACKET_TILEEVENT: packet = new TileEventPacket(); break;
    case PACKET_ENTITYEVENT: packet = new EntityEventPacket(); break;
    case PACKET_REQUESTCHUNK: packet = new RequestChunkPacket(); break;
    case PACKET_CHUNKDATA: packet = new ChunkDataPacket(); break;
    case PACKET_PLAYEREQUIPMENT: packet = new PlayerEquipmentPacket(); break;
    case PACKET_PLAYERARMOREQUIPMENT: packet = new PlayerArmorEquipmentPacket(); break;
    case PACKET_INTERACT: packet = new InteractPacket(); break;
    case PACKET_USEITEM: packet = new UseItemPacket(); break;
    case PACKET_PLAYERACTION: packet = new PlayerActionPacket(); break;
    case PACKET_HURTARMOR: packet = new HurtArmorPacket(); break;
    case PACKET_SETENTITYDATA: packet = new SetEntityDataPacket(); break;
    case PACKET_SETENTITYMOTION: packet = new SetEntityMotionPacket(); break;
    case PACKET_SETHEALTH: packet = new SetHealthPacket(); break;
    case PACKET_SETSPAWNPOSITION: packet = new SetSpawnPositionPacket(); break;
    case PACKET_ANIMATE: packet = new AnimatePacket(); break;
    case PACKET_SENDINVENTORY: packet = new SendInventoryPacket(); break;
    case PACKET_DROPITEM: packet = new DropItemPacket(); break;
    case PACKET_CONTAINERACK: packet = new ContainerAckPacket(); break;
    case PACKET_CONTAINEROPEN: packet = new ContainerOpenPacket(); break;
    case PACKET_CONTAINERCLOSE: packet = new ContainerClosePacket(); break;
    case PACKET_CONTAINERSETDATA: packet = new ContainerSetDataPacket(); break;
    case PACKET_CONTAINERSETSLOT: packet = new ContainerSetSlotPacket(); break;
    case PACKET_CONTAINERSETCONTENT: packet = new ContainerSetContentPacket(); break;
    case PACKET_CHAT: packet = new ChatPacket(); break;
    case PACKET_ENTITYDATA: packet = new EntityDataPacket(); break;
    case PACKET_ROTATEHEAD: packet = new RotateHeadPacket(); break;
    case PACKET_SETENTITYLINK: packet = new SetEntityLinkPacket(); break;
    case PACKET_PLAYERINPUT: packet = new PlayerInputPacket(); break;
    case PACKET_ADDPAINTING: packet = new AddPaintingPacket(); break;
    case PACKET_ADVENTURESETTINGS: packet = new AdventureSettingsPacket(); break;
    case PACKET_WORLDINFO: packet = new WorldInfoPacket(); break;
    case PACKET_WORLDREQUEST: packet = new WorldRequestPacket(); break;
    case PACKET_DISCONNECTREASON: packet = new DisconnectReasonPacket(); break;
    case PACKET_PASSWORDREQUEST: packet = new PasswordRequestPacket(); break;
    case PACKET_PASSWORDANSWER: packet = new PasswordAnswerPacket(); break;
    case PACKET_WORLDNOTICE: packet = new WorldNoticePacket(); break;
    }

    return packet;
}

bool MinecraftPackets::isForEntry(int id) {
    const int number = id - ID_USER_PACKET_ENUM;
    return number <= PACKET_READY || number == PACKET_DISCONNECTREASON || number == PACKET_PASSWORDREQUEST;
}

namespace PacketUtil {
signed char Rot_degreesToChar(float rot) {
    return (signed char)(rot / 360.0f * 256.0f);
}
float Rot_charToDegrees(signed char rot) {
    return ((float)rot) / 256.0f * 360.0f;
}

void Rot_entityToChar(const Entity* e, signed char& yRot, signed char& xRot) {
    xRot = Rot_degreesToChar(e->xRot);
    yRot = Rot_degreesToChar(e->yRot);
}

void Rot_charToEntity(Entity* e, signed char yRot, signed char xRot) {
    e->xRot = e->xRotO = Rot_charToDegrees(xRot);
    e->yRot = e->yRotO = Rot_charToDegrees(yRot);
}

void writeText(const std::string& text, RakNet::BitStream* stream) {
    stream->Write(RakNet::RakString::NonVariadic(text.c_str()));
}

std::string readText(RakNet::BitStream* stream) {
    RakNet::RakString text;
    stream->Read(text);
    return text.C_String();
}

void writeBytes(std::span<const unsigned char> bytes, RakNet::BitStream* stream) {
    for (const unsigned char byte : bytes)
        stream->Write(byte);
}

bool readBytes(std::span<unsigned char> bytes, RakNet::BitStream* stream) {
    for (unsigned char& byte : bytes)
        if (!stream->Read(byte)) return false;
    return true;
}

void writeItemInstance(const ItemInstance& item, RakNet::BitStream* stream) {
    short id = static_cast<short>(item.id);
    unsigned char count = static_cast<unsigned char>(item.count);
    short aux = static_cast<short>(item.getAuxValue());
    stream->Write(id);
    stream->Write(count);
    stream->Write(aux);
}

ItemInstance readItemInstance(RakNet::BitStream* stream) {
    short id = 0, aux = 0;
    unsigned char count = 0;
    stream->Read(id);
    stream->Read(count);
    stream->Read(aux);
    return makeItemInstance(id, count, aux);
}

int countThatFits(int count, RakNet::BitStream* stream, int bytes) {
    const int fits = static_cast<int>(stream->GetNumberOfUnreadBits() / 8 / bytes);
    if (count < 0) return 0;
    return count < fits ? count : fits;
}

ItemInstance makeItemInstance(int id, int count, int aux) {
    return Item::exists(id) ? ItemInstance(id, count, aux) : ItemInstance();
}
} // namespace PacketUtil
