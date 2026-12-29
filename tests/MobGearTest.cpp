#include <doctest/doctest.h>

#include <cmath>
#include <map>
#include <set>
#include <vector>

#include "MobArena.h"
#include "world/Difficulty.h"
#include "world/entity/item/ItemEntity.h"
#include "world/entity/monster/MobPack.h"
#include "world/entity/monster/PigZombie.h"
#include "world/entity/monster/Skeleton.h"
#include "world/entity/monster/Zombie.h"
#include "world/entity/projectile/Arrow.h"
#include "world/item/ArmorItem.h"
#include "world/item/Item.h"
#include "world/level/tile/Tile.h"
#include "world/phys/Vec3.h"

namespace {

struct GearWorld : public MobArena {
    template <class T> T* spawn(float x = 128.5f) { return add(new T(&level), x, 128.5f); }

    // Drops the item at the feet of the mob and says whether it took it
    bool offer(Mob* mob, const ItemInstance& item) {
        ItemEntity* entity = new ItemEntity(&level, mob->x, mob->y, mob->z, item);
        entity->throwTime = 0;
        level.addEntity(entity);
        mob->aiStep();
        const bool taken = entity->removed;
        entity->remove();
        return taken;
    }
};

bool holds(Mob* mob, const Item* item) {
    const ItemInstance* carried = mob->getCarriedItem();
    return carried && carried->id == item->id;
}

bool wearsOnHead(Mob* mob, const Item* item) {
    const ItemInstance* worn = mob->getArmor(ArmorItem::SLOT_HEAD);
    return worn && worn->id == item->id;
}

bool isArmoured(Mob& mob) {
    for (int slot = 0; slot < Mob::NUM_ARMOR; ++slot)
        if (mob.getArmor(slot)) return true;
    return false;
}

// How far 256 arrows stray from their average direction
float getArrowSpread(GearWorld& world, HumanoidMonster* shooter, Mob* target) {
    for (int i = 0; i < 256; ++i) {
        if (!shooter->fightsWithBow()) REQUIRE(world.offer(shooter, ItemInstance(Item::arrow, 64)));
        shooter->shootAt(target);
    }
    std::vector<Vec3> shots;
    Vec3 sum(0, 0, 0);
    for (Entity* e : world.level.getAllEntities()) {
        if (e->removed || e->getEntityTypeId() != EntityTypes::IdArrow) continue;
        shots.push_back(Vec3(e->xd, e->yd, e->zd));
        sum = sum.add(e->xd, e->yd, e->zd);
        e->remove();
    }
    REQUIRE(shots.size() == 256);
    float squares = 0;
    for (Vec3& shot : shots)
        squares += shot.distanceToSqr(Vec3(sum.x / 256, sum.y / 256, sum.z / 256));
    return std::sqrt(squares / 256);
}

// The next hit breaks the weapon
void wearOut(Mob* mob) {
    ItemInstance* weapon = mob->getCarriedItem();
    REQUIRE(weapon);
    weapon->setAuxValue(weapon->getMaxDamage());
}

} // namespace

TEST_CASE("A monster's pack holds four stacks") {
    MobPack pack;
    CHECK_FALSE(pack.getHeld());
    CHECK(pack.add(ItemInstance(Item::sword_iron, 1), false));
    CHECK(pack.add(ItemInstance(Item::coal, 40), true));
    CHECK(pack.add(ItemInstance(Item::coal, 20), true));
    CHECK(pack.add(ItemInstance(Item::coal, 20), true));
    CHECK(pack.add(ItemInstance(Item::bone, 1), true));
    CHECK_FALSE(pack.add(ItemInstance(Item::feather, 1), true));
    CHECK(pack.add(ItemInstance(Item::bone, 1), true));
    pack.hold(3);

    CompoundTag tag;
    pack.save(tag);
    MobPack loaded;
    loaded.load(tag);
    REQUIRE(loaded.getHeld());
    CHECK(loaded.getHeld()->id == Item::bone->id);
    CHECK(loaded.getHeld()->count == 2);
    CHECK_FALSE(loaded[0].isLoot);
    CHECK(loaded[1].isLoot);
}

TEST_CASE("A zombie wears and wields the best of what it picks up") {
    GearWorld world;
    Zombie* zombie = world.spawn<Zombie>();

    CHECK(world.offer(zombie, ItemInstance(Item::sword_wood, 1)));
    CHECK(holds(zombie, Item::sword_wood));
    CHECK(world.offer(zombie, ItemInstance(Item::sword_iron, 1)));
    CHECK(holds(zombie, Item::sword_iron));

    CHECK(world.offer(zombie, ItemInstance(Item::helmet_iron, 1)));
    CHECK(wearsOnHead(zombie, Item::helmet_iron));
    CHECK(world.offer(zombie, ItemInstance(Item::helmet_cloth, 1)));
    CHECK(wearsOnHead(zombie, Item::helmet_iron));

    // The wooden sword and the leather helmet are in the pack
    CHECK(world.offer(zombie, ItemInstance(Item::coal, 1)));
    CHECK_FALSE(world.offer(zombie, ItemInstance(Item::feather, 1)));
    CHECK(world.offer(zombie, ItemInstance(Item::helmet_diamond, 1)));
    CHECK(wearsOnHead(zombie, Item::helmet_diamond));
    // Room is made for a better weapon
    CHECK(world.offer(zombie, ItemInstance(Item::sword_emerald, 1)));
    CHECK(holds(zombie, Item::sword_emerald));

    zombie = world.reload(zombie);
    CHECK(holds(zombie, Item::sword_emerald));
    CHECK(wearsOnHead(zombie, Item::helmet_diamond));
}

TEST_CASE("A monster changes its armour for any better material") {
    GearWorld world;
    for (int slot = ArmorItem::SLOT_HEAD; slot <= ArmorItem::SLOT_FEET; ++slot) {
        CAPTURE(slot);
        Skeleton* skeleton = world.spawn<Skeleton>(120.5f + slot * 4);
        for (int tier = 0; tier < ArmorItem::NumTiers; ++tier) {
            CAPTURE(tier);
            const ArmorItem* armor = (ArmorItem*)ArmorItem::getArmorForSlot(slot, tier);
            CHECK(armor->armorType.tier == tier);
            CHECK(world.offer(skeleton, ItemInstance(armor, 1)));
            CHECK(skeleton->getArmor(slot)->id == armor->id);
            if (tier == 0) continue;
            // The worse one stays off
            const ArmorItem* worse = (ArmorItem*)ArmorItem::getArmorForSlot(slot, tier - 1);
            CHECK(worse->defense <= armor->defense);
            world.offer(skeleton, ItemInstance(worse, 1));
            CHECK(skeleton->getArmor(slot)->id == armor->id);
        }
    }
}

TEST_CASE("Without a weapon a monster shows some of its loot") {
    GearWorld world;
    Zombie* zombie = world.spawn<Zombie>();
    Zombie* victim = world.spawn<Zombie>(140.5f);

    CHECK(world.offer(zombie, ItemInstance(Item::coal, 1)));
    CHECK(holds(zombie, Item::coal));

    std::set<int> shown;
    for (int i = 0; i < 40; ++i) {
        CHECK(world.offer(zombie, ItemInstance(Tile::stoneBrick, 1)));
        shown.insert(zombie->getCarriedItem()->id);
    }
    CHECK(shown.size() == 2);
    // A block hits no harder than a fist
    CHECK(zombie->getAttackDamage(victim) == zombie->getDamageWith(nullptr));

    CHECK(world.offer(zombie, ItemInstance(Item::sword_iron, 1)));
    CHECK(holds(zombie, Item::sword_iron));
    wearOut(zombie);
    CHECK(zombie->doHurtTarget(victim));
    REQUIRE(zombie->getCarriedItem());
    CHECK(shown.count(zombie->getCarriedItem()->id) == 1);
}

TEST_CASE("A zombie shoots while a bow is its best weapon") {
    GearWorld world;
    Zombie* zombie = world.spawn<Zombie>();
    Zombie* target = world.spawn<Zombie>(134.5f);

    CHECK(world.offer(zombie, ItemInstance(Item::bow, 1)));
    CHECK_FALSE(zombie->fightsWithBow());
    CHECK(world.offer(zombie, ItemInstance(Item::arrow, 2)));
    CHECK(zombie->fightsWithBow());

    zombie->shootAt(target);
    CHECK(zombie->fightsWithBow());
    zombie->shootAt(target);
    CHECK_FALSE(zombie->fightsWithBow());
    // Without arrows the bow is no better than a fist
    CHECK(zombie->getAttackDamage(target) == zombie->getDamageWith(nullptr));
    int arrows = 0;
    for (Entity* e : world.level.getAllEntities()) {
        if (e->getEntityTypeId() != EntityTypes::IdArrow) continue;
        CHECK(((Arrow*)e)->playerArrow);
        ++arrows;
    }
    CHECK(arrows == 2);

    CHECK(world.offer(zombie, ItemInstance(Item::arrow, 2)));
    CHECK(zombie->fightsWithBow());
    CHECK(world.offer(zombie, ItemInstance(Item::sword_wood, 1)));
    CHECK(holds(zombie, Item::sword_wood));
    CHECK_FALSE(zombie->fightsWithBow());

    // It hits harder than an arrow even without its sword
    PigZombie* pigZombie = world.spawn<PigZombie>(150.5f);
    CHECK(world.offer(pigZombie, ItemInstance(Item::bow, 1)));
    CHECK(world.offer(pigZombie, ItemInstance(Item::arrow, 2)));
    wearOut(pigZombie);
    CHECK(pigZombie->doHurtTarget(target));
    CHECK_FALSE(pigZombie->fightsWithBow());
}

TEST_CASE("A zombie keeps its bow when the arrows run out") {
    GearWorld world;
    Zombie* zombie = world.spawn<Zombie>();
    Zombie* target = world.spawn<Zombie>(134.5f);

    CHECK(world.offer(zombie, ItemInstance(Item::chestplate_gold, 1)));
    CHECK(world.offer(zombie, ItemInstance(Item::bow, 1)));
    CHECK(world.offer(zombie, ItemInstance(Item::arrow, 1)));
    zombie->shootAt(target);
    CHECK_FALSE(zombie->fightsWithBow());

    CHECK(world.offer(zombie, ItemInstance(Item::coal, 1)));
    CHECK(world.offer(zombie, ItemInstance(Item::bone, 1)));
    CHECK(world.offer(zombie, ItemInstance(Item::feather, 1)));
    // Each piece of coal changes what it shows, until that is the bow
    for (int i = 0; i < 60 && !holds(zombie, Item::bow); ++i)
        world.offer(zombie, ItemInstance(Item::coal, 1));
    REQUIRE(holds(zombie, Item::bow));

    // No better than what it wears
    CHECK_FALSE(world.offer(zombie, ItemInstance(Item::chestplate_gold, 1)));
    CHECK(holds(zombie, Item::bow));
    CHECK(world.offer(zombie, ItemInstance(Item::arrow, 1)));
    CHECK(zombie->fightsWithBow());
}

TEST_CASE("A full pack gives up junk for a weapon") {
    GearWorld world;
    const Item* const junk[] = {Item::coal, Item::bone, Item::feather, Item::string};
    Zombie* zombie = world.spawn<Zombie>();
    Zombie* victim = world.spawn<Zombie>(140.5f);
    for (const Item* item : junk)
        CHECK(world.offer(zombie, ItemInstance(item, 1)));

    // Arrows are of no use before there is a bow
    CHECK_FALSE(world.offer(zombie, ItemInstance(Item::arrow, 2)));
    CHECK(world.offer(zombie, ItemInstance(Item::bow, 1)));
    CHECK(world.offer(zombie, ItemInstance(Item::arrow, 2)));
    CHECK(zombie->fightsWithBow());

    // The bow stays in the pack behind the sword
    CHECK(world.offer(zombie, ItemInstance(Item::sword_wood, 1)));
    CHECK(holds(zombie, Item::sword_wood));
    wearOut(zombie);
    CHECK(zombie->doHurtTarget(victim));
    CHECK(zombie->fightsWithBow());

    // It hits harder than an arrow, so a bow is junk to it
    PigZombie* pigZombie = world.spawn<PigZombie>(150.5f);
    for (const Item* item : junk)
        world.offer(pigZombie, ItemInstance(item, 1));
    CHECK_FALSE(world.offer(pigZombie, ItemInstance(Item::bow, 1)));
}

TEST_CASE("Spare bows make room for arrows") {
    GearWorld world;
    Zombie* zombie = world.spawn<Zombie>();
    for (int wear : {248, 201, 39, 203})
        CHECK(world.offer(zombie, ItemInstance(Item::bow, 1, wear)));
    CHECK_FALSE(world.offer(zombie, ItemInstance(Item::bow, 1)));

    // The least worn bow is the one that stays
    for (int i = 0; i < 3; ++i)
        CHECK(world.offer(zombie, ItemInstance(Item::arrow, 64)));
    CHECK(zombie->fightsWithBow());
    CHECK(zombie->getCarriedItem()->getDamageValue() == 39);
    CHECK_FALSE(world.offer(zombie, ItemInstance(Item::arrow, 64)));
    CHECK(zombie->fightsWithBow());
}

TEST_CASE("A skeleton gives its bow up for a sword that is twice as good") {
    GearWorld world;
    Skeleton* skeleton = world.spawn<Skeleton>();
    Zombie* victim = world.spawn<Zombie>(140.5f);

    CHECK(skeleton->fightsWithBow());
    CHECK(world.offer(skeleton, ItemInstance(Item::sword_stone, 1)));
    CHECK(skeleton->fightsWithBow());
    CHECK(world.offer(skeleton, ItemInstance(Item::sword_iron, 1)));
    CHECK(holds(skeleton, Item::sword_iron));
    CHECK_FALSE(skeleton->fightsWithBow());

    wearOut(skeleton);
    CHECK(skeleton->doHurtTarget(victim));
    CHECK(skeleton->fightsWithBow());
}

TEST_CASE("A skeleton swings its arm without a weapon too") {
    struct UnarmedSkeleton : public Skeleton {
        UnarmedSkeleton(Level* level) : Skeleton(level) { setStartingWeapon(ItemInstance()); }
    };
    GearWorld world;
    Skeleton* skeleton = world.spawn<UnarmedSkeleton>();
    Zombie* victim = world.spawn<Zombie>(131.5f);
    skeleton->setTarget(victim);
    REQUIRE(skeleton->getCarriedItem() == nullptr);

    const int health = victim->health;
    for (int i = 0; i < 200 && victim->health == health; ++i)
        world.tick(1);
    REQUIRE(victim->health < health);
    world.tick(4);
    CHECK(skeleton->getAttackAnim(1) > 0);
}

TEST_CASE("Skeletons shoot straighter on harder difficulties, and never better than a zombie") {
    GearWorld world;
    Zombie* target = world.spawn<Zombie>(140.5f);
    Zombie* zombie = world.spawn<Zombie>();
    CHECK(world.offer(zombie, ItemInstance(Item::bow, 1)));
    const float zombieSpread = getArrowSpread(world, zombie, target);
    zombie->remove();
    const std::map<int, float> spreads = {
        {Difficulty::EASY, 4.0f}, {Difficulty::NORMAL, 3.0f}, {Difficulty::HARD, 2.0f}, {Difficulty::NIGHTMARE, 1.0f}
    };
    for (const auto& [difficulty, spread] : spreads) {
        CAPTURE(difficulty);
        world.level.difficulty = difficulty;
        Skeleton* skeleton = world.spawn<Skeleton>();
        CHECK(getArrowSpread(world, skeleton, target) / zombieSpread == doctest::Approx(spread).epsilon(0.1));
        skeleton->remove();
    }
}

TEST_CASE("One skeleton in twenty spawns with a sword") {
    GearWorld world;
    const int count = 4000;
    int stone = 0, iron = 0;
    for (int i = 0; i < count; ++i) {
        Skeleton skeleton(&world.level);
        skeleton.finalizeMobSpawn();
        if (holds(&skeleton, Item::sword_stone))
            ++stone;
        else if (holds(&skeleton, Item::sword_iron))
            ++iron;
        else
            CHECK(holds(&skeleton, Item::bow));
    }
    CHECK(stone + iron > count * 0.035);
    CHECK(stone + iron < count * 0.065);
    // One in four is of iron
    CHECK(iron > (stone + iron) * 0.12);
    CHECK(iron < (stone + iron) * 0.4);
}

TEST_CASE("In a peaceful level monsters leave behind only what they picked up") {
    GearWorld world;
    Skeleton* skeleton = world.spawn<Skeleton>();
    const ItemInstance ownHelmet(Item::helmet_cloth, 1);
    skeleton->setArmor(ArmorItem::SLOT_HEAD, &ownHelmet);
    CHECK(world.offer(skeleton, ItemInstance(Item::boots_iron, 1)));
    CHECK(world.offer(skeleton, ItemInstance(Item::coal, 5)));
    world.takeDrops();

    world.level.difficulty = Difficulty::PEACEFUL;
    skeleton->tick();
    CHECK(skeleton->removed);
    const std::vector<ItemInstance> drops = world.takeDrops();
    CHECK(countOf(drops, Item::boots_iron) == 1);
    CHECK(countOf(drops, Item::coal) == 5);
    CHECK(countOf(drops, Item::bow) == 0);
    CHECK(countOf(drops, Item::helmet_cloth) == 0);
}

TEST_CASE("At death loot always drops, a starting weapon rarely and starting armour mostly") {
    GearWorld world;
    const int count = 2000;
    const ItemInstance ownHelmet(Item::helmet_iron, 1);
    int bows = 0, coal = 0, helmets = 0, intact = 0;
    std::set<int> wear;
    for (int i = 0; i < count; ++i) {
        Skeleton* skeleton = world.spawn<Skeleton>();
        skeleton->setArmor(ArmorItem::SLOT_HEAD, &ownHelmet);
        if (i % 100 == 0) CHECK(world.offer(skeleton, ItemInstance(Item::coal, 1)));
        skeleton->die(nullptr);
        skeleton->remove();
        for (const ItemInstance& drop : world.takeDrops()) {
            if (drop.id == Item::coal->id) ++coal;
            if (drop.id == Item::helmet_iron->id) {
                ++helmets;
                if (drop.getDamageValue() == 0) ++intact;
            }
            if (drop.id != Item::bow->id) continue;
            ++bows;
            wear.insert(drop.getDamageValue());
            CHECK(drop.getDamageValue() <= drop.getMaxDamage());
        }
        world.level.tickEntities();
    }
    CHECK(coal == count / 100);
    CHECK(bows > count * 0.07);
    CHECK(bows < count * 0.13);
    CHECK(wear.size() > 50);
    CHECK(helmets > count * 0.76);
    CHECK(helmets < count * 0.84);
    CHECK(intact > helmets * 0.45);
    CHECK(intact < helmets * 0.56);
}

TEST_CASE("Gear flies off a dead monster and lies for two seconds before anyone takes it") {
    GearWorld world;
    bool left = false, right = false;
    for (int i = 0; i < 30; ++i) {
        Skeleton* skeleton = world.spawn<Skeleton>();
        CHECK(world.offer(skeleton, ItemInstance(Item::coal, 1)));
        skeleton->die(nullptr);
        for (Entity* e : world.level.getAllEntities()) {
            if (!e->isItemEntity() || e->removed || ((ItemEntity*)e)->item.id != Item::coal->id) continue;
            CHECK(((ItemEntity*)e)->throwTime == 2 * SharedConstants::TicksPerSecond);
            CHECK(e->bb.y0 > skeleton->bb.y0 + 1);
            left |= e->xd < 0;
            right |= e->xd > 0;
        }
        world.takeDrops();
        skeleton->remove();
    }
    CHECK(left);
    CHECK(right);
}

TEST_CASE("Monsters spawn with armour more often on hard") {
    GearWorld world;

    world.level.difficulty = Difficulty::EASY;
    CHECK(world.level.getSpecialMultiplier() == 0);
    world.level.difficulty = Difficulty::HARD;
    CHECK(world.level.getSpecialMultiplier() == 1);
    world.level.difficulty = Difficulty::NORMAL;
    CHECK(world.level.getSpecialMultiplier() >= 0.375f);
    CHECK(world.level.getSpecialMultiplier() <= 0.625f);
}

TEST_CASE("On nightmare armour and weapons are twice as likely as on hard") {
    GearWorld world;
    const int count = 4000;
    int armoured[2] = {}, armed[2] = {};
    for (int i = 0; i < 2; ++i) {
        world.level.difficulty = i == 0 ? Difficulty::HARD : Difficulty::NIGHTMARE;
        for (int k = 0; k < count; ++k) {
            Zombie zombie(&world.level);
            zombie.finalizeMobSpawn();
            zombie.stopRiding(); // A baby may have come on a chicken
            if (isArmoured(zombie)) ++armoured[i];
            if (zombie.getCarriedItem()) ++armed[i];
        }
    }
    CHECK(armoured[0] > count * 0.105);
    CHECK(armoured[1] > armoured[0] * 1.5);
    CHECK(armoured[1] < armoured[0] * 2.6);
    CHECK(armed[0] > count * 0.03);
    CHECK(armed[1] > armed[0] * 1.3);
    CHECK(armed[1] < armed[0] * 3.2);
}
