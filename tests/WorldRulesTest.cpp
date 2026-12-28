#include <doctest/doctest.h>

#include <set>
#include <string>
#include <vector>

#include "MobArena.h"
#include "nbt/Tag.h"
#include "world/Difficulty.h"
#include "world/entity/monster/Creeper.h"
#include "world/entity/player/Inventory.h"
#include "world/entity/player/Player.h"
#include "world/item/ArmorItem.h"
#include "world/item/Item.h"
#include "world/level/LevelSettings.h"
#include "world/level/rules/WorldRules.h"
#include "world/level/storage/LevelData.h"
#include "world/level/tile/Tile.h"
#include "world/settings/NewWorld.h"

namespace {

// The fields that level.dat had before the worlds got rules
CompoundTag oldWorld(int gameType, int stopTime) {
    CompoundTag tag;
    tag.putLong("RandomSeed", 1);
    tag.putInt("GameType", gameType);
    tag.putLong("Time", 100);
    tag.putInt("DayCycleStopTime", stopTime);
    return tag;
}

} // namespace

TEST_CASE("Each rule has its own place, key and bit") {
    std::set<std::string> keys;
    for (const WorldRuleInfo& info : WorldRules::getAll()) {
        keys.insert(info.key);
        CHECK(&WorldRules::getInfo(info.rule) == &info);
        CHECK(WorldRules::find(info.key) == &info);
    }
    CHECK(keys.size() == WorldRules::Count);
    CHECK(WorldRules::find("noSuchRule") == nullptr);
}

TEST_CASE("A world of an older version has the usual rules") {
    const LevelData survival(oldWorld(GameType::Survival, -1));
    CHECK_FALSE(survival.hasDifficulty());
    CHECK(survival.getRules().countChanged(GameType::Survival) == 0);
    CHECK(survival.getSpawnMobs());
    CHECK_FALSE(survival.getRule(WorldRule::KeepInventory));
    CHECK_FALSE(survival.getRule(WorldRule::PlayerPasswords));
    CHECK(survival.getRule(WorldRule::NameTags));

    // Always Day of the old form is a rule now
    const LevelData creative(oldWorld(GameType::Creative, LevelData::AlwaysDayTime));
    CHECK_FALSE(creative.getSpawnMobs());
    CHECK_FALSE(creative.getRule(WorldRule::DayCycle));
    CHECK(creative.getRules().countChanged(GameType::Creative) == 1);
}

TEST_CASE("A world keeps its difficulty and only the rules that differ") {
    LevelData world(LevelSettings(1, GameType::Survival), "rules");
    const CompoundTag usual = world.createTag();
    CHECK_FALSE(usual.contains("Rules"));
    CHECK_FALSE(usual.contains("Difficulty"));

    world.setDifficulty(Difficulty::HARD);
    world.setRule(WorldRule::KeepInventory, true);
    world.setRule(WorldRule::DayCycle, false);
    world.setRule(WorldRule::FireSpread, false);
    world.setRule(WorldRule::FireSpread, true);
    const CompoundTag saved = world.createTag();
    CHECK(saved.getCompound("Rules").getTags().size() == 1);

    const LevelData loaded(saved);
    CHECK(loaded.getDifficulty() == Difficulty::HARD);
    CHECK(loaded.getRule(WorldRule::KeepInventory));
    CHECK(loaded.getRule(WorldRule::FireSpread));
    CHECK(loaded.getStopTime() == LevelData::AlwaysDayTime);
}

TEST_CASE("A rule that was not changed follows the mode of the world") {
    LevelData world(LevelSettings(1, GameType::Survival), "rules");
    world.setGameType(GameType::Creative);
    CHECK_FALSE(world.getRule(WorldRule::MobSpawning));
    world.setRule(WorldRule::MobSpawning, true);
    world.setGameType(GameType::Survival);
    CHECK(world.getRule(WorldRule::MobSpawning));
    CHECK(world.getRules().countChanged(GameType::Survival) == 0);
}

TEST_CASE("A new world starts with the rules of its form, the reset leaves those of entry") {
    NewWorld form;
    form.setName("New");
    form.seed = "17";
    form.setDifficulty(Difficulty::EASY);
    form.setRule(WorldRule::DayCycle, false);
    form.setRule(WorldRule::PlayerPasswords, true);
    CHECK(form.countChangedRules() == 1);
    CHECK(form.isRuleChanged(WorldRule::DayCycle));
    CHECK(form.canEditRule(WorldRule::PlayerPasswords));

    const LevelSettings settings = form.getLevelSettings();
    const LevelData world(settings, form.getName());
    CHECK(world.getSeed() == 17);
    CHECK(world.getDifficulty() == Difficulty::EASY);
    CHECK(world.getStopTime() == LevelData::AlwaysDayTime);

    form.resetRules();
    CHECK(form.countChangedRules() == 0);
    CHECK(form.getRule(WorldRule::PlayerPasswords));
}

TEST_CASE("A world keeps who reads the notices of the chat") {
    NewWorld form;
    CHECK(form.getNotices(NoticeTopic::World) == NoticeLevel::Named);
    CHECK(form.getNotices(NoticeTopic::Players) == NoticeLevel::Anonymous);
    CHECK_FALSE(LevelData(form.getLevelSettings(), "a").createTag().contains("Rules"));

    form.setNotices(NoticeTopic::World, NoticeLevel::Nobody);
    form.setNotices(NoticeTopic::Players, NoticeLevel::Operators);
    // The topic has no such level
    form.setNotices(NoticeTopic::World, NoticeLevel::Operators);
    CHECK(form.countChangedRules() == 0);
    form.resetRules();
    const LevelData world(LevelData(form.getLevelSettings(), "a").createTag());
    CHECK(world.getRules().getNotices().get(NoticeTopic::World) == NoticeLevel::Nobody);
    CHECK(world.getRules().getNotices().get(NoticeTopic::Players) == NoticeLevel::Operators);
}

TEST_CASE("Rules of players") {
    MobArena arena;
    LevelData& world = *arena.level.getLevelData();
    Player* player = arena.addPlayer(100.5f, 100.5f);
    Player* other = arena.addPlayer(103.5f, 100.5f);
    player->abilities.invulnerable = false;
    const DamageSource fall(DamageCause::Fall);

    SUBCASE("damage from falling") {
        world.setRule(WorldRule::FallDamage, false);
        CHECK_FALSE(player->hurt(fall, 5));
        CHECK(player->hurt(DamageSource(DamageCause::Lava), 5));
    }
    SUBCASE("combat, thrown things too") {
        world.setRule(WorldRule::PlayerCombat, false);
        arena.level.updateAdventureSettings();
        CHECK_FALSE(player->hurt(hitBy(other), 5));
        CHECK_FALSE(player->hurt(DamageSource(DamageCause::Projectile, nullptr, other), 5));
        // An own explosion
        CHECK(player->hurt(DamageSource(DamageCause::BlockExplosion, nullptr, player), 5));
    }
    SUBCASE("items after the death") {
        ItemInstance coal(Item::coal, 3);
        player->inventory->add(&coal);
        const ItemInstance boots(Item::boots_iron, 1);
        player->setArmor(ArmorItem::SLOT_FEET, &boots);
        SUBCASE("fall") {
            player->kill();
            CHECK_FALSE(player->isAlive());
            CHECK(countOf(arena.takeDrops(), Item::coal) == 3);
            CHECK(player->getArmor(ArmorItem::SLOT_FEET) == nullptr);
        }
        SUBCASE("stay") {
            world.setRule(WorldRule::KeepInventory, true);
            player->kill();
            CHECK(arena.takeDrops().empty());
            CHECK(player->getArmor(ArmorItem::SLOT_FEET) != nullptr);
        }
    }
}

TEST_CASE("Mobs that may not change blocks") {
    MobArena arena;
    arena.level.getLevelData()->setRule(WorldRule::MobGriefing, false);
    const int x = 100, z = 100;
    arena.fill(x, Floor, z, x + 3, Floor + 1, z + 1, Tile::dirt->id);
    Creeper* creeper = arena.add(new Creeper(&arena.level), x + 1.5f, (float)Floor + 1, z + 0.5f);
    Player* player = arena.addPlayer(x + 1.5f, z + 2.5f);
    player->abilities.invulnerable = false;
    const int health = player->health;

    arena.level.explode(creeper, creeper->x, creeper->y, creeper->z, 2.4f);
    CHECK(arena.level.getTile(x + 1, Floor, z) == Tile::dirt->id);
    CHECK(player->health < health);
    // TNT is not a mob
    arena.level.explode(nullptr, x + 1.5f, Floor + 1.0f, z + 0.5f, 2.4f);
    CHECK(arena.level.getTile(x + 1, Floor, z) == 0);
}

TEST_CASE("The sky stops where it is and goes on from there") {
    MobArena arena(1000);
    ServerLevel& level = arena.level;
    const long time = level.getTime();
    level.setDayCycle(false);
    CHECK(level.getLevelData()->getStopTime() == time);
    CHECK_FALSE(level.getRule(WorldRule::DayCycle));
    // The world itself does not stop
    level.setTime(time + 300);
    CHECK(level.getTimeOfDay(0) == level.dimension->getTimeOfDay(time, 0));
    level.setDayCycle(true);
    CHECK(level.getRule(WorldRule::DayCycle));
    CHECK(level.getTime() == time + Level::TICKS_PER_DAY);
}

TEST_CASE("A player changes the mode and gets the survival items back") {
    MobArena arena;
    Player player(&arena.level, false);
    player.clearItems();
    ItemInstance coal(Item::coal, 3);
    player.inventory->add(&coal);
    const std::vector<int> hotbar = player.inventory->getHotbar();

    player.setCreative(true);
    CHECK(player.isCreative());
    CHECK(player.inventory->getContainerSize() > Inventory::SurvivalSize + Inventory::MAX_SELECTION_SIZE);
    player.ownGameType = GameType::Creative;
    CompoundTag saved;
    player.saveWithoutId(saved);
    player.setCreative(false);
    CHECK_FALSE(player.isCreative());
    CHECK(player.inventory->getContainerSize() == Inventory::SurvivalSize + Inventory::MAX_SELECTION_SIZE);
    REQUIRE(player.inventory->getItem(Inventory::MAX_SELECTION_SIZE));
    CHECK(player.inventory->getItem(Inventory::MAX_SELECTION_SIZE)->count == 3);
    CHECK(player.inventory->getHotbar() == hotbar);

    // The own mode is saved, and so are the survival items of a creative player
    Player loaded(&arena.level, false);
    loaded.load(saved);
    CHECK(loaded.getGameType() == GameType::Creative);
    CHECK(loaded.inventory->getItem(Inventory::MAX_SELECTION_SIZE)->id == Item::coal->id);
    CHECK(player.ownGameType == GameType::Creative);
}

TEST_CASE("Blocks of a creative world leave items only for a survival player") {
    MobArena arena;
    arena.level.getLevelData()->setGameType(GameType::Creative);
    Player* player = arena.addPlayer(100.5f, 100.5f);
    player->setCreative(true);
    const auto pop = [&] {
        Tile::torch->popResource(&arena.level, 102, Floor, 100, ItemInstance(Item::coal, 1));
        return countOf(arena.takeDrops(), Item::coal);
    };
    CHECK(pop() == 0);
    player->setCreative(false);
    CHECK(pop() == 1);
}
