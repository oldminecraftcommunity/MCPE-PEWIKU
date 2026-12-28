#include <doctest/doctest.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "MobArena.h"
#include "SharedConstants.h"
#include "network/packet/PacketInclude.h"
#include "util/RakDataIO.h"
#include "world/entity/SynchedEntityData.h"
#include "world/entity/animal/Pig.h"
#include "world/entity/item/ItemEntity.h"
#include "world/entity/item/PrimedTnt.h"
#include "world/entity/player/Player.h"
#include "world/item/Item.h"
#include "world/level/chunk/LevelChunk.h"
#include "world/level/tile/entity/SignTileEntity.h"

// The expected bytes are those of MCPE 0.8.1 (protocol 14)

static std::string toHex(const unsigned char* bytes, unsigned count) {
    std::string hex;
    char buffer[3];
    for (unsigned i = 0; i < count; ++i) {
        std::snprintf(buffer, sizeof buffer, "%02x", bytes[i]);
        hex += buffer;
    }
    return hex;
}

// The spaces only separate the fields
static std::string withoutSpaces(std::string hex) {
    std::erase(hex, ' ');
    return hex;
}

static std::string write(Packet&& packet) {
    RakNet::BitStream stream;
    packet.write(&stream);
    return toHex(stream.GetData(), stream.GetNumberOfBytesUsed());
}

static std::string toString(const RakNet::RakString& text) {
    return text.C_String();
}

static void read(Packet& packet, const std::string& bytes) {
    RakNet::BitStream stream((unsigned char*)bytes.data(), (unsigned)bytes.size(), true);
    packet.read(&stream);
}

// The other side reads what this side wrote
static void send(Packet&& sent, Packet& received) {
    RakNet::BitStream stream;
    sent.write(&stream);
    RakNet::MessageID id;
    stream.Read(id);
    REQUIRE(id == stream.GetData()[0]);
    received.read(&stream);
    CHECK(stream.GetNumberOfUnreadBits() < 8);
}

static int packetId(MinecraftPacketIds id) {
    return ID_USER_PACKET_ENUM + (int)id;
}

TEST_CASE("packets have the numbers of 0.8.1") {
    CHECK(packetId(PACKET_LOGIN) == 0x82);
    CHECK(packetId(PACKET_MESSAGE) == 0x85);
    CHECK(packetId(PACKET_STARTGAME) == 0x87);
    CHECK(packetId(PACKET_ADDENTITY) == 0x8c);
    CHECK(packetId(PACKET_MOVEENTITY_POSROT) == 0x93);
    CHECK(packetId(PACKET_ROTATEHEAD) == 0x94);
    CHECK(packetId(PACKET_MOVEPLAYER) == 0x95);
    CHECK(packetId(PACKET_UPDATEBLOCK) == 0x98);
    CHECK(packetId(PACKET_CHUNKDATA) == 0x9f);
    CHECK(packetId(PACKET_USEITEM) == 0xa3);
    CHECK(packetId(PACKET_HURTARMOR) == 0xa6);
    CHECK(packetId(PACKET_SETENTITYMOTION) == 0xa8);
    CHECK(packetId(PACKET_SETENTITYLINK) == 0xa9);
    CHECK(packetId(PACKET_SETHEALTH) == 0xaa);
    CHECK(packetId(PACKET_DROPITEM) == 0xaf);
    CHECK(packetId(PACKET_CONTAINEROPEN) == 0xb0);
    CHECK(packetId(PACKET_CONTAINERACK) == 0xb5);
    CHECK(packetId(PACKET_CHAT) == 0xb6);
    CHECK(packetId(PACKET_ADVENTURESETTINGS) == 0xb7);
    CHECK(packetId(PACKET_ENTITYDATA) == 0xb8);
    CHECK(packetId(PACKET_PLAYERINPUT) == 0xb9);
}

// As the network does: from the number to a new packet
static std::unique_ptr<Packet> readBack(Packet& sent) {
    RakNet::BitStream stream;
    sent.write(&stream);
    RakNet::MessageID id;
    stream.Read(id);
    std::unique_ptr<Packet> received(MinecraftPackets::createPacket(id));
    REQUIRE(received != nullptr);
    received->read(&stream);
    CHECK(stream.GetNumberOfUnreadBits() < 8);
    return received;
}

template <class T> static T& as(const std::unique_ptr<Packet>& packet) {
    T* same = dynamic_cast<T*>(packet.get());
    REQUIRE(same != nullptr);
    return *same;
}

static std::string packed(const SynchedEntityData& data) {
    RakNet::BitStream stream;
    RakDataOutput output(stream);
    data.packAll(&output);
    return toHex(stream.GetData(), stream.GetNumberOfBytesUsed());
}

// The numbers of the checked packets
class PacketBytes
{
public:
    void check(Packet&& packet, const std::string& bytes) {
        checkWritten(packet, bytes);
        CHECK(write(std::move(*readBack(packet))) == withoutSpaces(bytes));
    }

    // For a packet that is not written again after reading
    void checkWritten(Packet& packet, const std::string& bytes) {
        const std::string written = write(std::move(packet));
        CHECK(written == withoutSpaces(bytes));
        checked.insert(std::stoi(written.substr(0, 2), nullptr, 16));
    }

    bool has(int id) const { return checked.count(id) == 1; }

private:
    std::set<int> checked;
};

TEST_CASE("every packet has the bytes of 0.8.1") {
    CHECK(SharedConstants::NetworkProtocolVersion == 14);
    const std::string one = "3f800000", two = "40000000", three = "40400000", xyz = one + two + three;
    MobArena arena;
    PacketBytes bytes;

    // The game
    bytes.check(LoginPacket("Bob", 14, 0x1234), "82 0003426f62 0000000e 0000000e 00001234 0000");
    bytes.check(LoginStatusPacket(LoginStatus::Failed_ServerOld), "83 00000002");
    bytes.check(ReadyPacket(ReadyPacket::READY_CLIENTGENERATION), "84 01");
    bytes.check(MessagePacket("Bob", "hi"), "85 0003426f62 00026869");
    LevelData stopped;
    stopped.setStopTime(5);
    bytes.check(SetTimePacket(stopped, 0x1234), "86 00000005 00");
    bytes.check(StartGamePacket(7, 3, 1, 5, 1, 2, 3), "87 00000007 00000003 00000001 00000005" + xyz);
    bytes.check(SetSpawnPositionPacket(1, 64, -2), "ab 00000001 fffffffe 40");
    bytes.check(ChatPacket("hi"), "b6 00026869");
    AdventureSettings settings;
    settings.noPvP = true;
    bytes.check(AdventureSettingsPacket(settings), "b7 00000002");

    // Blocks
    bytes.check(PlaceBlockPacket(1, 2, 64, 3, 4, 5, 6), "96 00000001 00000002 00000003 40 04 05 06");
    RemoveBlockPacket removeBlock;
    removeBlock.entityId = 1;
    removeBlock.x = 2;
    removeBlock.y = 64;
    removeBlock.z = 3;
    bytes.check(std::move(removeBlock), "97 00000001 00000002 00000003 40");
    bytes.check(UpdateBlockPacket(2, 64, 3, 5, 6), "98 00000002 00000003 40 05 06");
    bytes.check(
        ExplodePacket(1.5f, 64, 2, 3, {TilePos(0, 64, 4)}), "9a 3fc00000 42800000 40000000 40400000 00000001 ff 00 02"
    );
    bytes.check(LevelEventPacket(1000, 1, 2, -3, 4), "9b 03e8 0001 0002 fffd 00000004");
    bytes.check(TileEventPacket(1, 2, -3, 4, 5), "9c 00000001 00000002 fffffffd 00000004 00000005");
    bytes.check(RequestChunkPacket(1, 15), "9e 00000001 0000000f");
    // An empty compound tag without a name
    bytes.check(EntityDataPacket(5, 64, -1), "b8 0005 40 ffff 0a 0000 00");

    LevelChunk* chunk = arena.level.getChunk(1, 2);
    std::fill_n(chunk->updateMap, CHUNK_COLUMNS, 0);
    // The 16 blocks that hold the floor of the arena, in the second column of the second row
    chunk->updateMap[CHUNK_WIDTH + 1] = 1 << (Floor / 16);
    std::string blocks(16, '\0');
    blocks[(Floor - 1) % 16] = (char)Tile::rock->id;
    const std::string columns = std::string(2 * (CHUNK_WIDTH + 1), '0') + "40" +
                                toHex((const unsigned char*)blocks.data(), 16) + std::string(2 * 8, '0') +
                                std::string(2 * (CHUNK_COLUMNS - CHUNK_WIDTH - 2), '0');
    ChunkDataPacket chunkData(1, 2, chunk);
    bytes.checkWritten(chunkData, "9f 00000001 00000002" + columns);
    const std::unique_ptr<Packet> readChunk = readBack(chunkData);
    ChunkDataPacket& chunkRead = as<ChunkDataPacket>(readChunk);
    CHECK(chunkRead.x == 1);
    CHECK(chunkRead.z == 2);
    CHECK(toHex(chunkRead.chunkData.GetData(), chunkRead.chunkData.GetNumberOfBytesUsed()) == columns);

    // Entities
    Pig pig(&arena.level);
    pig.entityId = 1;
    pig.x = 1;
    pig.y = 2;
    pig.z = 3;
    pig.yRot = 90;
    pig.xRot = -45;
    AddMobPacket addMob(&pig);
    bytes.checkWritten(addMob, "88 00000001 0000000c" + xyz + "40 e0" + packed(*pig.getEntityData()));
    const std::unique_ptr<Packet> readMob = readBack(addMob);
    AddMobPacket& mob = as<AddMobPacket>(readMob);
    CHECK(mob.entityId == 1);
    CHECK(mob.type == pig.getEntityTypeId());
    CHECK(mob.z == 3);
    CHECK(mob.yRot == 90);
    CHECK(mob.xRot == -45);
    CHECK_FALSE(mob.unpack.empty());

    const RakNet::RakNetGUID guid(0x0102030405060708ull);
    Player player(&arena.level, false);
    player.name = "Bob";
    player.owner = guid;
    player.entityId = 1;
    player.heightOffset = 1.5f;
    player.x = 1;
    player.y = 3.5f;
    player.z = 3;
    player.yRot = 90;
    player.xRot = -45;
    putInHand(&player, ItemInstance(Item::coal, 5, 1));
    AddPlayerPacket addPlayer(&player);
    bytes.checkWritten(
        addPlayer, "89 0102030405060708 0003426f62 00000001" + xyz + "40 e0 0107 0001" + packed(*player.getEntityData())
    );
    const std::unique_ptr<Packet> readPlayer = readBack(addPlayer);
    AddPlayerPacket& added = as<AddPlayerPacket>(readPlayer);
    CHECK(added.owner == guid);
    CHECK(toString(added.name) == "Bob");
    CHECK(added.entityId == 1);
    CHECK(added.y == 2);
    CHECK(added.yRot == 90);
    CHECK(added.xRot == -45);
    CHECK(added.carriedItemId == Item::coal->id);
    CHECK(added.carriedItemAuxValue == 1);
    CHECK_FALSE(added.unpack.empty());
    bytes.check(RemovePlayerPacket(&player), "8a 00000001 0102030405060708");

    PrimedTnt tnt(&arena.level);
    tnt.entityId = 1;
    tnt.x = 1;
    tnt.y = 2;
    tnt.z = 3;
    tnt.xd = 0.5f;
    tnt.yd = -1;
    tnt.zd = 10; // more than a packet holds
    bytes.check(AddEntityPacket(&tnt), "8c 00000001 41" + xyz + "00000000");
    bytes.check(AddEntityPacket(&tnt, 7), "8c 00000001 41" + xyz + "00000007 0fa0 e0c0 79e0");
    bytes.check(RemoveEntityPacket(1), "8d 00000001");
    ItemEntity coal(&arena.level, 1, 2, 3, ItemInstance(Item::coal, 5, 1));
    coal.entityId = 1;
    coal.xd = 0.5f;
    coal.yd = -0.25f;
    coal.zd = 0;
    bytes.check(AddItemEntityPacket(&coal), "8e 00000001 0107 05 0001" + xyz + "40 e0 00");
    bytes.check(TakeItemEntityPacket(1, 2), "8f 00000001 00000002");
    bytes.check(MoveEntityPacket(), "90");
    MoveEntityPacket_PosRot move;
    move.set(1, 1, 2, 3, 90, 45);
    bytes.check(std::move(move), "93 00000001" + xyz + "42b40000 42340000");
    bytes.check(RotateHeadPacket(1, 90), "94 00000001 40");
    bytes.check(
        MovePlayerPacket(1, 1, 2, 3, 4, 5, 6), "95 00000001 3f800000 40000000 40400000 40a00000 40800000 40c00000"
    );
    AddPaintingPacket painting;
    painting.entityId = 1;
    painting.xTile = 2;
    painting.yTile = 64;
    painting.zTile = -3;
    painting.dir = 1;
    painting.motive = "Kebab";
    bytes.check(std::move(painting), "99 00000001 00000002 00000040 fffffffd 00000001 00054b65626162");
    bytes.check(EntityEventPacket(1, 3), "9d 00000001 03");
    SynchedEntityData data;
    data.define(0, (SynchedEntityData::TypeChar)0);
    data.define(1, (SynchedEntityData::TypeShort)0);
    data.define(2, (SynchedEntityData::TypeInt)0);
    // The first change sends every value
    data.set(2, (SynchedEntityData::TypeInt)1);
    CHECK(data.packDirty().size() == 3);
    data.set(0, (SynchedEntityData::TypeChar)5);
    data.set(1, (SynchedEntityData::TypeShort)300);
    // Only what changed. The type and the id, then the value, its low byte first
    bytes.check(SetEntityDataPacket(1, data), "a7 00000001 00 05 21 2c01 7f");
    bytes.check(SetEntityMotionPacket(1, 0.5f, -1, 0), "a8 00000001 0fa0 e0c0 0000");
    bytes.check(SetEntityLinkPacket(SetEntityLinkPacket::RIDING, 1, 2), "a9 00000001 00000002 00000000");

    // Players
    bytes.check(PlayerEquipmentPacket(1, 256, 2, 9), "a0 00000001 0100 0002 09");
    bytes.check(PlayerEquipmentPacket(1, 0, 0, -1), "a0 00000001 0000 0000 ff");
    PlayerArmorEquipmentPacket armor;
    armor.entityId = 1;
    armor.head = 42;
    armor.torso = -1;
    armor.legs = 44;
    armor.feet = 45;
    bytes.check(std::move(armor), "a1 00000001 2a ff 2c 2d");
    bytes.check(InteractPacket(InteractPacket::Attack, 1, 5), "a2 02 00000001 00000005");
    const ItemInstance item(Item::coal, 5, 1);
    player.y = 2;
    bytes.check(
        UseItemPacket(1, 64, -2, 4, &item, player, 0.5f, 1, 0),
        "a3 00000001 00000040 fffffffe 00000004 0107 01 00000001 3f000000 3f800000 00000000" + xyz
    );
    bytes.check(
        PlayerActionPacket(PlayerActionPacket::RELEASE_USE_ITEM, 1, 64, -2, 4, 7),
        "a4 00000005 00000001 00000040 fffffffe 00000004 00000007"
    );
    bytes.check(HurtArmorPacket(-3), "a6 fd");
    bytes.check(SetHealthPacket(20), "aa 14");
    bytes.check(AnimatePacket(AnimatePacket::Swing, 5), "ac 01 00000005");
    bytes.check(RespawnPacket(&player), "ad 00000001" + xyz);
    // A bool is one bit
    bytes.check(PlayerInputPacket(1, 2, true, true), "b9 3f800000 40000000 c0");

    // Items: the id, the count, the data
    const std::string coalBytes = "0107 05 0001", noItem = "0000 00 0000";
    SendInventoryPacket inventory;
    inventory.entityId = 1;
    inventory.extra = SendInventoryPacket::ExtraDrop;
    inventory.numItems = 1;
    inventory.items.assign(1 + SendInventoryPacket::NumArmorItems, ItemInstance());
    inventory.items[0] = item;
    bytes.check(std::move(inventory), "ae 00000001 01 0001" + coalBytes + noItem + noItem + noItem + noItem);
    bytes.check(DropItemPacket(1, item), "af 00000001 00" + coalBytes);
    bytes.check(ContainerOpenPacket(3, 2, 27, 1, 64, -1), "b0 03 02 1b 00000001 00000040 ffffffff");
    bytes.check(ContainerClosePacket(3), "b1 03");
    bytes.check(ContainerSetSlotPacket(3, 2, item), "b2 03 0002" + coalBytes);
    bytes.check(ContainerSetDataPacket(3, 1, 200), "b3 03 0001 00c8");
    ContainerSetContentPacket content(3, std::vector<ItemInstance>(1, item));
    content.hotbar = {9, -1};
    bytes.check(std::move(content), "b4 03 0001" + coalBytes + "0002 00000009 ffffffff");
    bytes.check(ContainerAckPacket(3, 7, true), "b5 03 0007 80");

    for (int id = 0; id < NUM_PACKETS; ++id) {
        const int number = ID_USER_PACKET_ENUM + id;
        CAPTURE(number);
        const bool known = std::unique_ptr<Packet>(MinecraftPackets::createPacket(number)) != nullptr;
        CHECK(bytes.has(number) == known);
    }
}

TEST_CASE("the packets of Pewiku have numbers that MCPE 0.8.1 skips") {
    CHECK(packetId(PACKET_WORLDINFO) == 0xe5);
    CHECK(packetId(PACKET_PASSWORDANSWER) == 0xe9);
    CHECK(packetId(PACKET_WORLDNOTICE) == 0xea);

    PacketBytes bytes;
    WorldInfo info;
    info.name = "A";
    info.gameType = GameType::Creative;
    info.rules = 0x100f;
    info.maxPlayers = 5;
    info.players.push_back({7, "B", PlayerRole::Operator, GameType::Undefined, false, true});
    info.bans.push_back({"C", std::chrono::year(1970) / 1 / 2});
    info.bans.push_back({"D"});
    WorldPlayer away{-1, "E", PlayerRole::Guest, GameType::Creative};
    away.isAway = away.isBanned = true;
    info.awayPlayers.push_back(away);
    bytes.check(
        WorldInfoPacket(info),
        "e5 000141 01 0000100f 0005 0001 00000007 000142 01 ff 01 0002 000143 00000001 000144 00000000"
        "0001 ffffffff 000145 00 01 04 03 02"
    );
    bytes.check(WorldRequestPacket({WorldRequest::Kind::SetRule, 2, 1, "hi"}), "e6 02 00000002 00000001 00026869");
    bytes.check(DisconnectReasonPacket(DisconnectReason::Banned), "e7 02");
    WorldNotice notice{WorldNotice::Kind::PlayerGameType, "B", 0, GameType::Creative, "", "C"};
    notice.isAboutReader = true;
    bytes.check(WorldNoticePacket(notice), "ea 06 00 01 01 000142 000143 0000");
    notice = {WorldNotice::Kind::Rule, "", 12, 1};
    notice.isOwn = true;
    bytes.check(WorldNoticePacket(notice), "ea 02 0c 01 02 0000 0000 0000");

    PasswordQuestion question{PasswordLock::Nick, true, true};
    question.iterations = 1000;
    question.salt.fill(0x11);
    question.nonce.fill(0x22);
    std::string salt, nonce, key;
    for (int i = 0; i < 16; ++i) {
        salt += "11";
        nonce += "2222";
        key += "3333";
    }
    bytes.check(PasswordRequestPacket(question), "e8 01 03 000003e8" + salt + nonce);
    PasswordAnswer answer{PasswordLock::Operator};
    answer.nonce = question.nonce;
    answer.key.fill(0x33);
    bytes.check(PasswordAnswerPacket(answer), "e9 02" + nonce + key);
}

TEST_CASE("a cut packet of Pewiku does no harm") {
    struct Receiver : NetEventCallback {
        void handle(const RakNet::RakNetGUID&, PasswordRequestPacket*) override { ++handled; }
        void handle(const RakNet::RakNetGUID&, PasswordAnswerPacket*) override { ++handled; }
        int handled = 0;
    } receiver;
    PasswordRequestPacket request;
    read(request, std::string("\x01\x00\x00\x00\x10\x00zz", 8));
    request.handle(RakNet::RakNetGUID(), &receiver);
    // Billions of rounds would stop the game
    read(request, std::string("\x01\x00\x7f\xff\xff\xff", 6) + std::string(48, 'z'));
    request.handle(RakNet::RakNetGUID(), &receiver);
    PasswordAnswerPacket answer;
    read(answer, std::string(64, 'z'));
    answer.handle(RakNet::RakNetGUID(), &receiver);
    CHECK(receiver.handled == 0);

    WorldInfoPacket info;
    read(
        info, std::string(
                  "\x00\x01"
                  "A"
                  "\x01\x00\x00\x00\x00\x00\x05\xff\xff\x00",
                  13
              )
    );
    CHECK(info.info.players.empty());
    CHECK(info.info.bans.empty());
}

TEST_CASE("the seed has 4 bytes on every system") {
    CHECK(
        write(StartGamePacket(-2, 3, 1, 5, 1, 2, 3)) ==
        withoutSpaces("87 fffffffe 00000003 00000001 00000005 3f800000 40000000 40400000")
    );
}

TEST_CASE("the time has 4 bytes on every system") {
    LevelData level;
    CHECK(write(SetTimePacket(level, 0x1234)) == withoutSpaces("86 00001234 80"));
}

TEST_CASE("movement is not sent again and goes on its own channel") {
    std::unique_ptr<Packet> received(MinecraftPackets::createPacket(packetId(PACKET_MOVEPLAYER)));
    MovePlayerPacket player(1, 0, 0, 0, 0, 0, 0);
    MoveEntityPacket_PosRot mob;
    SetEntityMotionPacket motion(1, 0, 0, 0);
    const Packet* movement[] = {received.get(), &player, &mob, &motion};
    for (const Packet* packet : movement) {
        CHECK(packet->reliability == UNRELIABLE_SEQUENCED);
        CHECK(packet->channel == Packet::MovementChannel);
    }

    std::unique_ptr<Packet> block(MinecraftPackets::createPacket(packetId(PACKET_UPDATEBLOCK)));
    CHECK(block->channel == 0);
}

TEST_CASE("entities come and go in the order of the block changes") {
    const MinecraftPacketIds ids[] = {
        PACKET_ADDENTITY,     PACKET_ADDITEMENTITY, PACKET_ADDMOB,       PACKET_ADDPAINTING,
        PACKET_ADDPLAYER,     PACKET_REMOVEENTITY,  PACKET_REMOVEPLAYER, PACKET_TAKEITEMENTITY,
        PACKET_SETENTITYDATA, PACKET_SETENTITYLINK, PACKET_EXPLODE,
    };
    for (MinecraftPacketIds id : ids) {
        std::unique_ptr<Packet> packet(MinecraftPackets::createPacket(packetId(id)));
        CHECK(packet->reliability == RELIABLE_ORDERED);
        CHECK(packet->channel == 0);
    }
    CHECK(RemoveEntityPacket(1).reliability == RELIABLE_ORDERED);
    CHECK(TakeItemEntityPacket(1, 2).reliability == RELIABLE_ORDERED);
}

TEST_CASE("a count from the network stops where the data ends") {
    RakNet::BitStream noBlocks;
    noBlocks.Write(1.0f);
    noBlocks.Write(2.0f);
    noBlocks.Write(3.0f);
    noBlocks.Write(4.0f);
    noBlocks.Write(-1);
    ExplodePacket explode;
    explode.read(&noBlocks);
    CHECK(explode.toBlow.empty());

    RakNet::BitStream oneBlock;
    oneBlock.Write(1.0f);
    oneBlock.Write(2.0f);
    oneBlock.Write(3.0f);
    oneBlock.Write(4.0f);
    oneBlock.Write(0x7fffffff);
    oneBlock.Write((signed char)1);
    oneBlock.Write((signed char)0);
    oneBlock.Write((signed char)-1);
    ExplodePacket one;
    one.read(&oneBlock);
    CHECK(one.toBlow.size() == 1);

    RakNet::BitStream oneItem;
    oneItem.Write((unsigned char)0);
    oneItem.Write((short)30000);
    PacketUtil::writeItemInstance(ItemInstance(1, 1, 0), &oneItem);
    oneItem.Write((short)0);
    ContainerSetContentPacket content;
    content.read(&oneItem);
    CHECK(content.items.size() == 1);
}

TEST_CASE("a packet cut short keeps zeros") {
    RakNet::BitStream empty;
    MovePlayerPacket move;
    move.read(&empty);
    CHECK(move.entityId == 0);
    CHECK(move.x == 0);
    UpdateBlockPacket block;
    block.read(&empty);
    CHECK(block.blockId == 0);
}

static int unpackedCount(RakNet::BitStream& stream) {
    RakDataInput input(stream);
    SynchedEntityData::DataList items = SynchedEntityData::unpack(&input);
    for (DataItem* item : items)
        delete item;
    return (int)items.size();
}

TEST_CASE("entity data ends with its input") {
    RakNet::BitStream noEnd;
    noEnd.Write((char)0x00);
    noEnd.Write((char)5);
    CHECK(unpackedCount(noEnd) == 1);

    // Type 7 does not exist
    RakNet::BitStream unknownType;
    unknownType.Write('\xe0');
    unknownType.Write((char)0x7f);
    CHECK(unpackedCount(unknownType) == 0);
}

TEST_CASE("the difficulty goes with the adventure settings") {
    AdventureSettings settings;
    settings.noPvP = true;
    CHECK(write(AdventureSettingsPacket(settings)) == withoutSpaces("b7 00000002"));
    AdventureSettingsPacket received;
    send(AdventureSettingsPacket(settings), received);
    CHECK_FALSE(received.hasDifficulty());

    for (int difficulty = Difficulty::PEACEFUL; difficulty <= Difficulty::NIGHTMARE; ++difficulty) {
        send(AdventureSettingsPacket(settings, difficulty), received);
        REQUIRE(received.hasDifficulty());
        CHECK(received.getDifficulty() == difficulty);
        AdventureSettings copy;
        received.fillIn(copy);
        CHECK(copy.noPvP);
        CHECK_FALSE(copy.noPvM);
    }
    received.flags = ~0u;
    CHECK_FALSE(received.hasDifficulty());
}

TEST_CASE("the content of a container ends with the hotbar") {
    ContainerSetContentPacket packet(0, std::vector<ItemInstance>(1, ItemInstance(1, 2, 3)));
    packet.hotbar = {9, -1};
    ContainerSetContentPacket received;
    send(std::move(packet), received);
    REQUIRE(received.items.size() == 1);
    CHECK(received.items[0].id == 1);
    CHECK(received.hotbar == std::vector<int>({9, -1}));

    ContainerSetContentPacket cut;
    read(cut, std::string("\0\0\0\x7f\xff\0\0\0\1", 9));
    CHECK(cut.hotbar == std::vector<int>({1}));
}

TEST_CASE("an unknown item from the network becomes an empty one") {
    for (int id : {-5, 0, 250, 511, 512, 30000}) {
        CAPTURE(id);
        CHECK(PacketUtil::makeItemInstance(id, 3, 1).isNull());
    }
    CHECK(PacketUtil::makeItemInstance(Item::coal->id, 3, 1).count == 3);
}

TEST_CASE("an item of another version is not shown") {
    AddPlayerPacket player;
    AddItemEntityPacket dropped;
    PlayerEquipmentPacket held;
    dropped.itemCount = 3;

    // A pumpkin of 0.8.1
    player.carriedItemId = dropped.itemId = 86;
    held.itemId = 86;
    CHECK(player.getCarriedItem().isNull());
    CHECK(dropped.getItem().isNull());
    CHECK(held.getItem().isNull());

    player.carriedItemId = dropped.itemId = (short)Item::coal->id;
    held.itemId = (unsigned short)Item::coal->id;
    CHECK(player.getCarriedItem().id == Item::coal->id);
    CHECK(dropped.getItem().count == 3);
    CHECK(held.getItem().id == Item::coal->id);
}

TEST_CASE("armor of another version is not worn") {
    MobArena arena;
    Player* player = arena.addPlayer(8, 8);
    PlayerArmorEquipmentPacket packet(player);
    for (int id = 0; id < 128; ++id)
        if (!Item::exists(id + 256)) packet.head = (signed char)id;
    REQUIRE(packet.head > 0);
    packet.torso = (signed char)(Item::chestplate_iron->id - 256);
    packet.fillIn(player);
    CHECK(ItemInstance::matchesNulls(player->getArmor(ArmorItem::SLOT_HEAD), nullptr));
    REQUIRE(player->getArmor(ArmorItem::SLOT_TORSO));
    CHECK(player->getArmor(ArmorItem::SLOT_TORSO)->id == Item::chestplate_iron->id);
}

TEST_CASE("a login of an older version is read") {
    LoginPacket packet;
    read(packet, std::string("\0\3Bob\0\0\0\x09\0\0\0\x09", 13));
    CHECK(toString(packet.clientName) == "Bob");
    CHECK(packet.clientNetworkVersion == 9);
    CHECK(packet.clientNetworkVersion < SharedConstants::NetworkProtocolLowestSupportedVersion);
}

TEST_CASE("the name of a player is not a format") {
    LoginPacket received;
    send(LoginPacket("100%s%n", 14, 1), received);
    CHECK(toString(received.clientName) == "100%s%n");
}

static std::string signBytes(const std::string& nbt) {
    return std::string("\0\5\x40\xff\xff", 5) + nbt;
}

TEST_CASE("the text of a sign goes through the network") {
    SignTileEntity sent;
    sent.x = 5;
    sent.y = 64;
    sent.z = -1;
    sent.messages[0] = "Привет";
    sent.messages[3] = "100%s";
    std::unique_ptr<Packet> packet(sent.getUpdatePacket());

    EntityDataPacket received;
    send(std::move(*packet), received);
    CHECK(received.x == 5);
    CHECK(received.y == 64);
    CHECK(received.z == -1);
    SignTileEntity sign;
    sign.onUpdatePacket(received.data);
    CHECK(sign.messages[0] == "Привет");
    CHECK(sign.messages[3] == "100%s");

    SignTileEntity finished;
    finished.setEditable(false);
    finished.onUpdatePacket(received.data);
    CHECK(finished.messages[0] == "");
}

TEST_CASE("broken data of a sign keeps its text") {
    const std::string openTag("\x0a\0\0", 3);
    std::string nested;
    for (int i = 0; i < 100000; ++i)
        nested += openTag;

    for (const std::string& nbt :
         {std::string(), std::string("\x08\0\0\0\0", 5), openTag, nested.substr(0, 900), nested}) {
        EntityDataPacket packet;
        read(packet, signBytes(nbt));
        CHECK(packet.x == 5);
        SignTileEntity sign;
        sign.messages[0] = "text";
        sign.onUpdatePacket(packet.data);
        CHECK(sign.messages[0] == "text");
    }
}
