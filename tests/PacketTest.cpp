#include <doctest/doctest.h>

#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "SharedConstants.h"
#include "TestWorld.h"
#include "network/packet/PacketInclude.h"
#include "util/RakDataIO.h"
#include "world/entity/SynchedEntityData.h"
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
    return ID_USER_PACKET_ENUM + id;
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

TEST_CASE("packets have the bytes of 0.8.1") {
    CHECK(SharedConstants::NetworkProtocolVersion == 14);
    CHECK(write(LoginPacket("Bob", 14, 0x1234)) == "82" "0003426f62" "0000000e" "0000000e" "00001234" "0000");
    CHECK(write(MessagePacket("Bob", "hi")) == "85" "0003426f62" "00026869");
    CHECK(write(MovePlayerPacket(1, 1, 2, 3, 4, 5, 6)) ==
        "95" "00000001" "3f800000" "40000000" "40400000" "40a00000" "40800000" "40c00000");
    CHECK(write(PlayerEquipmentPacket(1, 256, 2, 9)) == "a0" "00000001" "0100" "0002" "09");
    CHECK(write(PlayerEquipmentPacket(1, 0, 0, -1)) == "a0" "00000001" "0000" "0000" "ff");
    CHECK(write(ContainerOpenPacket(3, 2, 27, 1, 64, -1)) == "b0" "03" "02" "1b" "00000001" "00000040" "ffffffff");
    CHECK(write(RotateHeadPacket(1, 90)) == "94" "00000001" "40");
    CHECK(write(SetEntityLinkPacket(SetEntityLinkPacket::RIDING, 1, 2)) == "a9" "00000001" "00000002" "00000000");
    // A bool is one bit
    CHECK(write(PlayerInputPacket(1, 2, true, true)) == "b9" "3f800000" "40000000" "c0");
}

TEST_CASE("the seed has 4 bytes on every system") {
    CHECK(write(StartGamePacket(-2, 3, 1, 5, 1, 2, 3)) ==
        "87" "fffffffe" "00000003" "00000001" "00000005" "3f800000" "40000000" "40400000");
}

TEST_CASE("the time has 4 bytes on every system") {
    LevelData level;
    CHECK(write(SetTimePacket(level, 0x1234)) == "86" "00001234" "80");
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
    const MinecraftPacketIds ids[] = {PACKET_ADDENTITY, PACKET_ADDITEMENTITY, PACKET_ADDMOB, PACKET_ADDPAINTING,
        PACKET_ADDPLAYER, PACKET_REMOVEENTITY, PACKET_REMOVEPLAYER, PACKET_TAKEITEMENTITY, PACKET_SETENTITYDATA,
        PACKET_SETENTITYLINK, PACKET_EXPLODE};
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
    noBlocks.Write(1.0f); noBlocks.Write(2.0f); noBlocks.Write(3.0f); noBlocks.Write(4.0f);
    noBlocks.Write(-1);
    ExplodePacket explode;
    explode.read(&noBlocks);
    CHECK(explode.toBlow.empty());

    RakNet::BitStream oneBlock;
    oneBlock.Write(1.0f); oneBlock.Write(2.0f); oneBlock.Write(3.0f); oneBlock.Write(4.0f);
    oneBlock.Write(0x7fffffff);
    oneBlock.Write((signed char)1); oneBlock.Write((signed char)0); oneBlock.Write((signed char)-1);
    ExplodePacket one;
    one.read(&oneBlock);
    CHECK(one.toBlow.size() == 1);

    RakNet::BitStream oneItem;
    oneItem.Write((unsigned char)0); oneItem.Write((short)30000);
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
    for (DataItem* item : items) delete item;
    return (int)items.size();
}

TEST_CASE("entity data ends with its input") {
    RakNet::BitStream noEnd;
    noEnd.Write((char)0x00); noEnd.Write((char)5);
    CHECK(unpackedCount(noEnd) == 1);

    // Type 7 does not exist
    RakNet::BitStream unknownType;
    unknownType.Write((char)0xe0); unknownType.Write((char)0x7f);
    CHECK(unpackedCount(unknownType) == 0);
}

TEST_CASE("the difficulty goes with the adventure settings") {
    AdventureSettings settings;
    settings.noPvP = true;
    CHECK(write(AdventureSettingsPacket(settings)) == "b7" "00000002");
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
    initWorldStatics();
    ContainerSetContentPacket packet(0, std::vector<ItemInstance>(1, ItemInstance(1, 2, 3)));
    packet.hotbar = { 9, -1 };
    ContainerSetContentPacket received;
    send(std::move(packet), received);
    REQUIRE(received.items.size() == 1);
    CHECK(received.items[0].id == 1);
    CHECK(received.hotbar == std::vector<int>({ 9, -1 }));

    ContainerSetContentPacket cut;
    read(cut, std::string("\0\0\0\x7f\xff\0\0\0\1", 9));
    CHECK(cut.hotbar == std::vector<int>({ 1 }));
}

TEST_CASE("an unknown item from the network becomes an empty one") {
    initWorldStatics();
    for (int id : { -5, 0, 250, 511, 512, 30000 }) {
        CAPTURE(id);
        CHECK(PacketUtil::makeItemInstance(id, 3, 1).isNull());
    }
    CHECK(PacketUtil::makeItemInstance(Item::coal->id, 3, 1).count == 3);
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
    for (int i = 0; i < 100000; ++i) nested += openTag;

    for (const std::string& nbt : { std::string(), std::string("\x08\0\0\0\0", 5), openTag, nested.substr(0, 900), nested }) {
        EntityDataPacket packet;
        read(packet, signBytes(nbt));
        CHECK(packet.x == 5);
        SignTileEntity sign;
        sign.messages[0] = "text";
        sign.onUpdatePacket(packet.data);
        CHECK(sign.messages[0] == "text");
    }
}
