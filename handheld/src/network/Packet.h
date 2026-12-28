#ifndef _MINECRAFT_NETWORK_PACKET_H_
#define _MINECRAFT_NETWORK_PACKET_H_

#include "NetEventCallback.h"

#include <span>
#include <string>

#include <raknet/MessageIdentifiers.h>
#include <raknet/RakNetTypes.h>
#include <raknet/BitStream.h>
#include <raknet/PacketPriority.h>

class LevelChunk;

// The numbers of MCPE 0.8.1; not all of the packets are used
enum MinecraftPacketIds {
    PACKET_KEEPALIVE = 0,

    PACKET_LOGIN,
    PACKET_LOGINSTATUS,
    PACKET_READY,

    PACKET_MESSAGE,
    PACKET_SETTIME,

    PACKET_STARTGAME,

    PACKET_ADDMOB,
    PACKET_ADDPLAYER,
    PACKET_REMOVEPLAYER,
    PACKET_TELEPORTENTITY,

    PACKET_ADDENTITY,
    PACKET_REMOVEENTITY,
    PACKET_ADDITEMENTITY,
    PACKET_TAKEITEMENTITY,

    PACKET_MOVEENTITY,
    PACKET_MOVEENTITY_POS,
    PACKET_MOVEENTITY_ROT,
    PACKET_MOVEENTITY_POSROT,
    PACKET_ROTATEHEAD,
    PACKET_MOVEPLAYER,

    PACKET_PLACEBLOCK,
    PACKET_REMOVEBLOCK,
    PACKET_UPDATEBLOCK,

    PACKET_ADDPAINTING,

    PACKET_EXPLODE,

    PACKET_LEVELEVENT,
    PACKET_TILEEVENT,
    PACKET_ENTITYEVENT,

    PACKET_REQUESTCHUNK,
    PACKET_CHUNKDATA,

    PACKET_PLAYEREQUIPMENT,
    PACKET_PLAYERARMOREQUIPMENT,
    PACKET_INTERACT,
    PACKET_USEITEM,
    PACKET_PLAYERACTION,
    PACKET_UPDATEARMOR,
    PACKET_HURTARMOR,

    PACKET_SETENTITYDATA,
    PACKET_SETENTITYMOTION,
    PACKET_SETENTITYLINK,
    PACKET_SETHEALTH,
    PACKET_SETSPAWNPOSITION,

    PACKET_ANIMATE,
    PACKET_RESPAWN,

    PACKET_SENDINVENTORY,
    PACKET_DROPITEM,

    PACKET_CONTAINEROPEN,
    PACKET_CONTAINERCLOSE,
    PACKET_CONTAINERSETSLOT,
    PACKET_CONTAINERSETDATA,
    PACKET_CONTAINERSETCONTENT,
    PACKET_CONTAINERACK,

    PACKET_CHAT,

    PACKET_ADVENTURESETTINGS,
    PACKET_ENTITYDATA,
    PACKET_PLAYERINPUT,
    /*
    PACKET_PRELOGIN,
    PACKET_CHAT,
    PACKET_SETEQUIPPEDITEM,
    PACKET_SETSPAWNPOSITION,

    PACKET_PLAYERACTION,
    PACKET_SETCARRIEDITEM,
    PACKET_ENTITYACTIONATPOSITION,
    PACKET_PLAYERCOMMAND,

    PACKET_ADDENTITY,
    PACKET_ADDMOB,
    PACKET_ADDPAINTING,
    PACKET_PLAYERINPUT,
    PACKET_SETENTITYMOTION,
    PACKET_REMOVEENTITY,

    PACKET_MOVEENTITY,
    PACKET_SETRIDING,
    PACKET_ENTITYDATA,

    PACKET_CHUNKVISIBILITY,
    PACKET_BLOCKREGIONUPDATE,
    PACKET_CHUNKBLOCKUPDATE,
    PACKET_BLOCKUPDATE,
    PACKET_BLOCKEVENT,

    PACKET_GAMEEVENT,
    PACKET_ADDGLOBALENTITY,

    PACKET_CONTAINEROPEN,
    PACKET_CONTAINERCLOSE,
    PACKET_CONTAINERCLICK,
    PACKET_CONTAINERSETSLOT,
    PACKET_CONTAINERSETCONTENT,
    PACKET_CONTAINERSETDATA,
    PACKET_CONTAINERACK,

    PACKET_SIGNUPDATE,
    PACKET_AWARDSTAT,

    PACKET_DISCONNECT,
    */

    PACKET_END_ID,

    // Only Pewiku has these, MCPE 0.8.1 skips them
    PACKET_WORLDINFO = 100,
    PACKET_WORLDREQUEST,
    PACKET_DISCONNECTREASON,
    PACKET_PASSWORDREQUEST,
    PACKET_PASSWORDANSWER,
    PACKET_WORLDNOTICE,
};

const int NUM_PACKETS = PACKET_END_ID;

class Packet
{
public:
    // Ordered packets keep their order among themselves and with the changes of blocks
    explicit Packet(PacketReliability reliability = RELIABLE, char channel = 0);
    virtual ~Packet() = default;

    virtual void write(RakNet::BitStream* bitStream) = 0;
    virtual void read(RakNet::BitStream* bitStream) = 0;

    virtual void handle(const RakNet::RakNetGUID& source, NetEventCallback* callback) = 0;

    // A position is out of date at once: movement is not sent again, a late older one is dropped,
    // and lost ordered packets do not hold it back
    static constexpr char MovementChannel = 1;

    PacketPriority priority;
    PacketReliability reliability;
    char channel;
};

class MinecraftPackets
{
public:
    static Packet* createPacket(int id);
    // The first byte of a packet: the numbers below are messages of RakNet itself
    static RakNet::MessageID getMessageId(MinecraftPacketIds id) {
        return (RakNet::MessageID)(ID_USER_PACKET_ENUM + (int)id);
    }
    // A guest listens only to these until the host lets it in
    static bool isForEntry(int id);
};

namespace PacketUtil {
signed char Rot_degreesToChar(float rot);
float Rot_charToDegrees(signed char rot);
void Rot_entityToChar(const Entity* e, signed char& yRot, signed char& xRot);
void Rot_charToEntity(Entity* e, signed char yRot, signed char xRot);

void writeText(const std::string& text, RakNet::BitStream* stream);
std::string readText(RakNet::BitStream* stream);
void writeBytes(std::span<const unsigned char> bytes, RakNet::BitStream* stream);
// False when the stream is too short
bool readBytes(std::span<unsigned char> bytes, RakNet::BitStream* stream);

// An item takes 5 bytes: id, count, aux value
const int ItemBytes = 5;
void writeItemInstance(const ItemInstance& item, RakNet::BitStream* stream);
ItemInstance readItemInstance(RakNet::BitStream* stream);
// A count read from the network, cut to the entries of `bytes` each that the rest of the stream holds
int countThatFits(int count, RakNet::BitStream* stream, int bytes);
// An item that this version does not have becomes an empty one
ItemInstance makeItemInstance(int id, int count, int aux);
} // namespace PacketUtil

#endif
