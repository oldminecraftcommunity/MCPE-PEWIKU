#include <doctest/doctest.h>

#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "Damage.h"
#include "SharedConstants.h"
#include "TestWorld.h"
#include "client/ClientId.h"
#include "client/player/InventoryMirror.h"
#include "nbt/Tag.h"
#include "network/RakNetInstance.h"
#include "network/packet/PacketInclude.h"
#include "server/ServerLevel.h"
#include "world/entity/player/Inventory.h"
#include "world/entity/player/Player.h"
#include "world/item/ArmorItem.h"
#include "world/level/LevelSettings.h"
#include "world/level/storage/LevelData.h"
#include "world/level/storage/LevelStorageSource.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/storage/PlayerStorage.h"
#include "world/level/tile/Tile.h"

// What a guest has and what the host keeps of it

namespace {

const int First = Inventory::MAX_SELECTION_SIZE;

struct World {
    explicit World(int gameType = GameType::Survival)
        : level(&storage, "guests", LevelSettings(1, gameType), SharedConstants::GeneratorVersion) {
        level.raknetInstance = &nobody;
    }

    MemoryLevelStorage storage;
    IRakNetInstance nobody;
    ServerLevel level;
};

class LocalTestPlayer : public Player
{
public:
    explicit LocalTestPlayer(Level* level) : Player(level, false) {}
    bool isLocalPlayer() const override { return true; }
};

// Takes the packets of the guest the way the host does
class HostConnection : public IRakNetInstance
{
public:
    explicit HostConnection(Player& copy) : copy(copy) {}

    void send(Packet& packet) override {
        ++packets;
        RakNet::BitStream stream;
        packet.write(&stream);
        RakNet::MessageID id;
        stream.Read(id);
        if (id == MinecraftPackets::getMessageId(PACKET_CONTAINERSETSLOT)) {
            ContainerSetSlotPacket received;
            received.read(&stream);
            BaseContainerMenu* menu = copy.getMenu(received.containerId);
            REQUIRE(menu);
            menu->setSlot(received.slot, &received.item);
        } else {
            REQUIRE(id == MinecraftPackets::getMessageId(PACKET_CONTAINERSETCONTENT));
            ContainerSetContentPacket received;
            received.read(&stream);
            CHECK(received.containerId == (int)InventoryMenu::CONTAINER_ID);
            copy.inventory->setHotbar(received.hotbar);
        }
    }

    Player& copy;
    int packets = 0;
};

struct Guest {
    Guest() : player(&world.level, false), copy(&world.level, false), host(copy), mirror(player, host) {}

    void start() {
        mirror.start(player.inventoryMenu);
        mirror.start(player.armorMenu);
    }

    void add(Item* item, int count) {
        ItemInstance stack(item, count);
        player.inventory->add(&stack);
    }

    // Both sides have the same after a tick
    void check() {
        mirror.tick();
        checkSame(player.inventoryMenu.getItems(), copy.inventoryMenu.getItems());
        checkSame(player.armorMenu.getItems(), copy.armorMenu.getItems());
        CHECK(player.inventory->getHotbar() == copy.inventory->getHotbar());
    }

    static void checkSame(const std::vector<ItemInstance>& a, const std::vector<ItemInstance>& b) {
        REQUIRE(a.size() == b.size());
        for (unsigned i = 0; i < a.size(); ++i) {
            CAPTURE(i);
            CHECK(a[i].matches(&b[i]));
        }
    }

    World world;
    Player player, copy;
    HostConnection host;
    InventoryMirror mirror;
};

void wear(Player& player, int slot, Item* item, int damage) {
    const ItemInstance armor(item, 1, damage);
    player.setArmor(slot, &armor);
}

int countEntities(Level& level) {
    return (int)level.entities.size();
}

// A new folder, removed after the test
struct Folder {
    explicit Folder(const std::string& path) : path(path) {
        std::filesystem::remove_all(path);
        std::filesystem::create_directory(path);
    }
    ~Folder() { std::filesystem::remove_all(path); }

    std::string file(int clientId) const { return path + "/players/" + std::to_string(clientId) + ".dat"; }
    const std::string path;
};

} // namespace

TEST_CASE("The host knows every change of a guest's inventory") {
    initWorldStatics();
    Guest guest;
    guest.start();

    guest.add(Item::coal, 10);
    guest.add(Item::stick, 64);
    guest.add(Item::pickAxe_iron, 1);
    guest.check();
    CHECK(guest.copy.inventory->getItem(First)->id == Item::coal->id);

    SUBCASE("taken from a stack") {
        guest.player.inventory->removeItem(First, 3);
    }
    SUBCASE("used up") {
        guest.player.inventory->clearSlot(0);
    }
    SUBCASE("moved in the hotbar") {
        guest.player.inventory->moveToHotbar(0, First + 2);
    }
    SUBCASE("worn out") {
        guest.player.inventory->getItem(First + 2)->hurt(5);
    }
    SUBCASE("armor") {
        wear(guest.player, ArmorItem::SLOT_TORSO, Item::chestplate_iron, 7);
    }
    SUBCASE("all dropped") {
        guest.player.inventory->dropAll(true);
    }
    guest.check();
}

TEST_CASE("The host keeps the stack that it gave back") {
    initWorldStatics();
    Guest guest;
    guest.start();
    guest.add(Item::coal, 10);
    guest.check();

    // The guest has spent one, and the host has answered with ten
    guest.player.inventory->removeItem(First, 1);
    guest.check();
    ItemInstance stack(Item::coal, 10);
    guest.player.inventoryMenu.setSlot(0, &stack);
    guest.check();
    CHECK(guest.copy.inventory->getItem(First)->count == 10);
}

TEST_CASE("A guest sends only what has changed") {
    initWorldStatics();
    Guest guest;
    guest.add(Item::coal, 10);
    guest.mirror.tick();
    // The items of the host have not come yet
    CHECK(guest.host.packets == 0);

    guest.start();
    guest.mirror.tick();
    CHECK(guest.host.packets == 0);

    guest.add(Item::coal, 1);
    guest.mirror.tick();
    CHECK(guest.host.packets == 1);
    guest.mirror.tick();
    CHECK(guest.host.packets == 1);
}

TEST_CASE("The hotbar from the network points only into the inventory") {
    initWorldStatics();
    World world;
    Player player(&world.level, false);
    player.inventory->setHotbar({First, 3, 1000, -7});
    CHECK(player.inventory->getHotbar() == std::vector<int>({First, -1, -1, -1, -1, -1, -1, -1, -1}));
}

TEST_CASE("The slot of the held item selects its place in the hotbar") {
    initWorldStatics();
    World world;
    Player player(&world.level, false);
    Inventory& inventory = *player.inventory;
    for (Item* item : {Item::coal, Item::stick, Item::flint}) {
        ItemInstance stack(item, 1);
        inventory.add(&stack);
    }

    inventory.selectInventorySlot(First + 1);
    CHECK(inventory.selected == 1);
    REQUIRE(inventory.getSelected());
    CHECK(inventory.getSelected()->id == Item::stick->id);

    inventory.selectInventorySlot(Inventory::NO_SLOT);
    CHECK(inventory.selected == 3);
    CHECK(inventory.getSelected() == nullptr);
}

TEST_CASE("Every slot of the creative inventory fits into a packet") {
    initWorldStatics();
    World world(GameType::Creative);
    Player player(&world.level, true);
    CHECK(player.inventory->getContainerSize() <= (int)PlayerEquipmentPacket::NO_SLOT);
}

TEST_CASE("The menus of a player") {
    initWorldStatics();
    World world;
    Player player(&world.level, false);
    CHECK(player.getMenu(0) == &player.inventoryMenu);
    CHECK(player.getMenu(120) == &player.armorMenu);
    CHECK(player.getMenu(1) == nullptr);

    ItemInstance coal(Item::coal, 1);
    for (int slot : {-1, 36, 1000})
        player.inventoryMenu.setSlot(slot, &coal);
    for (int slot : {-1, 0, 4})
        player.armorMenu.setSlot(slot, &coal);
    CHECK(player.inventory->getNumEmptySlots() == 36);
    CHECK(player.getArmorTypeHash() == 0);
}

TEST_CASE("A dead player loses its items, the host drops them") {
    initWorldStatics();
    World world;
    Player player(&world.level, false);
    ItemInstance coal(Item::coal, 10);
    player.inventory->add(&coal);
    // Nothing on the head
    wear(player, ArmorItem::SLOT_TORSO, Item::chestplate_iron, 7);

    int dropped = 2;
    SUBCASE("at the host") {}
    SUBCASE("at the guest") {
        world.level.isClientSide = true;
        dropped = 0;
    }
    const int before = countEntities(world.level);
    player.die(nullptr);
    CHECK(countEntities(world.level) == before + dropped);
    CHECK(player.inventory->getNumEmptySlots() == 36);
    CHECK(player.getArmorTypeHash() == 0);
    world.level.isClientSide = false;
}

TEST_CASE("A guest comes back with its items") {
    initWorldStatics();
    World world;
    const Folder folder("guest_test");
    const PlayerStorage storage(folder.path);

    Player guest(&world.level, false);
    guest.clientId = 1234;
    guest.moveTo(40.5f, 90, 50.5f, 30, 10);
    guest.health = 7;
    for (Item* item : {Item::coal, Item::pickAxe_iron}) {
        ItemInstance stack(item, 1);
        guest.inventory->add(&stack);
    }
    guest.inventory->getItem(First + 1)->hurt(5);
    guest.inventory->setHotbar({-1, First + 1, First});
    wear(guest, ArmorItem::SLOT_FEET, Item::boots_iron, 3);
    storage.save(guest);
    // Again over the old file
    storage.save(guest);

    Player back(&world.level, false);
    CHECK_FALSE(storage.load(back));
    back.clientId = 4321;
    CHECK_FALSE(storage.load(back));
    back.clientId = guest.clientId;
    REQUIRE(storage.load(back));

    CHECK(back.x == guest.x);
    CHECK(back.y == guest.y);
    CHECK(back.yRot == guest.yRot);
    CHECK(back.health == 7);
    Guest::checkSame(guest.inventoryMenu.getItems(), back.inventoryMenu.getItems());
    Guest::checkSame(guest.armorMenu.getItems(), back.armorMenu.getItems());
    REQUIRE(back.inventory->getItem(0));
    CHECK(back.inventory->getItem(0)->id == Item::pickAxe_iron->id);
}

TEST_CASE("The backup is read instead of a missing or damaged file of a guest") {
    // A signature of 4 bytes comes first
    constexpr std::size_t TagsAt = 12;
    initWorldStatics();
    World world;
    const Folder folder("guest_test");
    const PlayerStorage storage(folder.path);
    Player guest(&world.level, false);
    guest.clientId = 1234;
    const std::string file = folder.file(guest.clientId);

    const auto save = [&](int health) {
        guest.health = health;
        storage.save(guest);
    };
    // The health of the guest that comes back, 0 for a new one
    const auto load = [&] {
        Player back(&world.level, false);
        back.clientId = guest.clientId;
        return storage.load(back) ? back.health : 0;
    };

    for (const Damage& damage : Damages) {
        CAPTURE(damage.what);
        save(1);
        save(2);
        damageFile(file, TagsAt, damage);
        CHECK(load() == 1);
        // It does not become the backup
        save(3);
        CHECK(load() == 3);
        std::filesystem::remove(file);
        CHECK(load() == 1);
        damageFile(file + "_old", TagsAt, damage);
        CHECK(load() == 0);
    }
}

TEST_CASE("The player of the world is not a guest") {
    initWorldStatics();
    World world;
    Player guest(&world.level, false);
    LocalTestPlayer local(&world.level);
    guest.health = 3;
    local.health = 5;

    const auto savedHealth = [](LevelData& data, const std::vector<Player*>& players) {
        return data.createTag(players).getCompound("Player").getShort("Health");
    };
    LevelData data;
    CHECK(savedHealth(data, {&guest}) == 0);
    CHECK(savedHealth(data, {&guest, &local}) == 5);

    // A dedicated server has no local player and keeps the one of the world
    CompoundTag loaded;
    loaded.putShort("Health", 9);
    data.setLoadedPlayerTag(loaded);
    CHECK(savedHealth(data, {&guest}) == 9);
}

TEST_CASE("The id of the game is made up once") {
    const char* path = "./clientId.txt";
    std::remove(path);
    const int id = ClientId(".").getId();
    CHECK(id > 0);
    CHECK(ClientId(".").getId() == id);

    std::ofstream(path) << "not a number";
    const int other = ClientId(".").getId();
    CHECK(other > 0);
    CHECK(ClientId(".").getId() == other);
    std::remove(path);
}

TEST_CASE("Copies of the game that run from one folder have their own ids") {
    int firstId, secondId;
    {
        const ClientId first("."), second(".");
        CHECK(first.getCopyNumber() == 1);
        CHECK(second.getCopyNumber() == 2);
        firstId = first.getId();
        secondId = second.getId();
        CHECK(firstId != secondId);
    }
    {
        const ClientId first("."), second(".");
        CHECK(first.getId() == firstId);
        CHECK(second.getId() == secondId);
    }
    std::remove("./clientId.txt");
    std::remove("./clientId2.txt");
}

TEST_CASE("Copies of the game keep the world of a server apart") {
    const std::string first = LevelStorageSource::getTempLevelId(1), second = LevelStorageSource::getTempLevelId(2);
    CHECK(first != second);
    CHECK(LevelStorageSource::isTempLevelId(first));
    CHECK(LevelStorageSource::isTempLevelId(second));
    CHECK_FALSE(LevelStorageSource::isTempLevelId("world"));
}

TEST_CASE("The id of a read only folder is for one run") {
    const ClientId id("./no such folder");
    CHECK(id.getId() > 0);
    CHECK(id.getCopyNumber() == 1);
}
