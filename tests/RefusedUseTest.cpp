#include <doctest/doctest.h>

#include <memory>
#include <vector>

#include "MobArena.h"
#include "network/RakNetInstance.h"
#include "network/RefusedUse.h"
#include "network/packet/PacketInclude.h"
#include "world/Facing.h"
#include "world/entity/player/Inventory.h"
#include "world/entity/player/Player.h"
#include "world/item/Item.h"
#include "world/level/tile/Tile.h"

namespace {

// Reads what the host sends as the guest does
class GuestConnection : public IRakNetInstance
{
public:
    void send(const RakNet::RakNetGUID&, Packet& packet) override {
        CHECK(packet.reliability == RELIABLE_ORDERED);
        RakNet::BitStream stream;
        packet.write(&stream);
        RakNet::MessageID id;
        stream.Read(id);
        if (id == MinecraftPackets::getMessageId(PACKET_UPDATEBLOCK)) {
            blocks.emplace_back().read(&stream);
        } else {
            REQUIRE(id == MinecraftPackets::getMessageId(PACKET_CONTAINERSETSLOT));
            slots.emplace_back().read(&stream);
        }
    }

    std::vector<UpdateBlockPacket> blocks;
    std::vector<ContainerSetSlotPacket> slots;
};

GuestConnection refuse(Player& guest) {
    GuestConnection connection;
    RefusedUse::takeBack(
        connection, guest, UseItemPacket(8, Floor - 1, 9, Facing::UP, guest.inventory->getSelected(), guest, 0, 0, 0)
    );
    return connection;
}

} // namespace

TEST_CASE("A guest gets back the block that the host refuses") {
    MobArena arena;
    Player* guest = arena.addPlayer(20, 20);
    putInHand(guest, ItemInstance(Tile::stoneBrick, 10));
    const GuestConnection connection = refuse(*guest);

    REQUIRE(connection.blocks.size() == 2);
    CHECK(connection.blocks[0].y == Floor - 1);
    CHECK((int)connection.blocks[0].blockId == arena.level.getTile(8, Floor - 1, 9));
    CHECK(connection.blocks[0].blockId != 0);
    CHECK(connection.blocks[1].x == 8);
    CHECK(connection.blocks[1].y == Floor);
    CHECK(connection.blocks[1].z == 9);
    CHECK(connection.blocks[1].blockId == 0);

    REQUIRE(connection.slots.size() == 1);
    CHECK(connection.slots[0].containerId == (int)InventoryMenu::CONTAINER_ID);
    CHECK(guest->inventoryMenu.getItems()[connection.slots[0].slot].id == Tile::stoneBrick->id);
    CHECK(connection.slots[0].item.id == Tile::stoneBrick->id);
    CHECK(connection.slots[0].item.count == 10);
}

TEST_CASE("Only a spent stack comes back") {
    MobArena arena;
    Player* guest = arena.addPlayer(20, 20);
    SUBCASE("nothing in the hand") {}
    SUBCASE("a tool") {
        putInHand(guest, ItemInstance(Item::pickAxe_iron, 1));
    }
    SUBCASE("a creative player") {
        putInHand(guest, ItemInstance(Tile::stoneBrick, 10));
        guest->abilities.instabuild = true;
    }
    const GuestConnection connection = refuse(*guest);
    CHECK(connection.blocks.size() == 2);
    CHECK(connection.slots.empty());
}
