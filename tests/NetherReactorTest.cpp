#include <doctest/doctest.h>

#include <set>

#include "SharedConstants.h"
#include "TestWorld.h"
#include "server/ServerLevel.h"
#include "world/item/Item.h"
#include "world/item/ItemInstance.h"
#include "world/level/LevelSettings.h"
#include "world/level/storage/MemoryLevelStorage.h"
#include "world/level/tile/entity/NetherReactorTileEntity.h"

TEST_CASE("nether reactor low odds loot comes from its own table") {
    initWorldStatics();
    MemoryLevelStorage storage;
    ServerLevel level(&storage, "reactor", LevelSettings(1, GameType::Survival), SharedConstants::GeneratorVersion);
    NetherReactorTileEntity reactor;
    reactor.setLevelAndPos(&level, 128, 64, 128);

    const std::set<int> allowed = {
        Item::arrow->id, Item::bed->id, Item::bone->id, Item::book->id, Item::bow->id,
        Item::bowl->id, Item::feather->id, Item::painting->id, Item::door_wood->id,
    };
    for (int i = 0; i < 1000; ++i) {
        CHECK(allowed.count(reactor.GetLowOddsSpawnItem().id) == 1);
    }
}
