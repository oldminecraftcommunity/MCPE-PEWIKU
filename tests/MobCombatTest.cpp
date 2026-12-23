#include <doctest/doctest.h>

#include <cmath>
#include <vector>

#include "MobArena.h"
#include "network/packet/AnimatePacket.h"
#include "util/Mth.h"
#include "world/Difficulty.h"
#include "world/entity/ai/PathNavigation.h"
#include "world/entity/animal/Pig.h"
#include "world/entity/animal/Sheep.h"
#include "world/entity/item/ItemEntity.h"
#include "world/entity/monster/Creeper.h"
#include "world/entity/monster/PigZombie.h"
#include "world/entity/monster/Zombie.h"
#include "world/entity/player/Player.h"
#include "world/entity/projectile/Snowball.h"
#include "world/item/Item.h"
#include "world/level/tile/Tile.h"
#include "world/phys/HitResult.h"

namespace {

template <class T> void killByPlayer(MobArena& arena, Player* player, int count, bool babies) {
    for (int i = 0; i < count; ++i) {
        T mob(&arena.level);
        mob.setBaby(babies);
        mob.moveTo(140.5f, Floor, 140.5f, 0, 0);
        mob.hurt(hitBy(player), DeadlyDamage);
    }
}

} // namespace

TEST_CASE("Monsters leave loot only when a player fought them") {
    MobArena arena;
    Player* player = arena.addPlayer(100.5f, 100.5f);
    const int count = 3000;

    for (int i = 0; i < count; ++i) {
        Zombie zombie(&arena.level);
        zombie.moveTo(140.5f, Floor, 140.5f, 0, 0);
        zombie.hurt(DamageSource(DamageCause::Fire), DeadlyDamage);
    }
    CHECK(arena.countDrops(Item::feather) == 0);
    CHECK(arena.countDrops(Item::ironIngot) == 0);

    killByPlayer<Zombie>(arena, player, count, false);
    CHECK(arena.countDrops(Item::feather) > count * 0.21);
    CHECK(arena.countDrops(Item::feather) < count * 0.29);
    const int rare =
        arena.countDrops(Item::ironIngot) + arena.countDrops(Item::carrot) + arena.countDrops(Item::potato);
    CHECK(rare > count * 0.014);
    CHECK(rare < count * 0.037);
    CHECK(arena.countDrops(Item::ironIngot) > 0);
}

TEST_CASE("Babies leave as much loot, and pig zombies only gold") {
    MobArena arena;
    Player* player = arena.addPlayer(100.5f, 100.5f);
    const int count = 1000;
    killByPlayer<Zombie>(arena, player, count, true);
    CHECK(countOf(arena.takeDrops(), Item::feather) > count * 0.19);

    for (bool babies : {false, true}) {
        killByPlayer<PigZombie>(arena, player, count, babies);
        const std::vector<ItemInstance> drops = arena.takeDrops();
        CHECK(countOf(drops, Item::goldIngot) > count * 0.43);
        CHECK(countOf(drops, Item::goldIngot) < count * 0.57);
        for (const Item* zombieLoot : {Item::feather, Item::ironIngot, Item::carrot, Item::potato})
            CHECK(countOf(drops, zombieLoot) == 0);
    }
}

TEST_CASE("The hit of a player counts for loot during five seconds") {
    MobArena arena;
    Player* player = arena.addPlayer(100.5f, 100.5f);
    for (int wait : {60, 140}) {
        for (int i = 0; i < 40; ++i) {
            Zombie* zombie = arena.add(new Zombie(&arena.level), 110.5f + i, 140.5f);
            zombie->hurt(hitBy(player), 1);
        }
        arena.tick(wait);
        const EntityList entities = arena.level.getAllEntities();
        for (Entity* e : entities)
            if (e->getEntityTypeId() == MobTypes::Zombie) e->hurt(DamageSource(DamageCause::Void), DeadlyDamage);
        const int feathers = arena.countDrops(Item::feather);
        if (wait < 100)
            CHECK(feathers > 0);
        else
            CHECK(feathers == 0);
        for (Entity* e : arena.level.getAllEntities())
            if (!e->isPlayer()) e->remove();
        arena.tick(1);
    }
}

TEST_CASE("Fire goes over from the attacker") {
    MobArena arena;
    Zombie* zombie = arena.add(new Zombie(&arena.level), 110.5f, 110.5f);
    zombie->setOnFire(8);
    const int seconds[] = {0, 2, 4, 6, 6};
    for (int difficulty = Difficulty::EASY; difficulty <= Difficulty::NIGHTMARE; ++difficulty) {
        arena.level.difficulty = difficulty;
        Pig pig(&arena.level);
        pig.hurt(hitBy(zombie), 1);
        CHECK(pig.onFire == seconds[difficulty] * SharedConstants::TicksPerSecond);
    }

    Zombie calm(&arena.level);
    Pig pig(&arena.level);
    pig.hurt(hitBy(&calm), 1);
    CHECK_FALSE(pig.isOnFire());
}

TEST_CASE("A lit creeper explodes even with nobody near") {
    MobArena arena;
    Player* player = arena.addPlayer(100.5f, 100.5f);
    ItemInstance* flint = putInHand(player, ItemInstance(Item::flintAndSteel, 1));
    REQUIRE(flint);
    Creeper* creeper = arena.add(new Creeper(&arena.level), 140.5f, 140.5f);

    arena.tick(60);
    CHECK_FALSE(creeper->isIgnited());
    player->interact(creeper);
    CHECK(creeper->isIgnited());
    CHECK(flint->getDamageValue() == 1);
    creeper->setSwellDir(-1);

    arena.tick(20);
    CHECK_FALSE(creeper->removed);
    CHECK(creeper->getSwelling(1) > 0.5f);
    arena.tick(20);
    CHECK_FALSE(arena.has(creeper));
}

TEST_CASE("A creeper killed while it swells calms down") {
    MobArena arena;
    Player* player = arena.addPlayer(100.5f, 100.5f);
    REQUIRE(putInHand(player, ItemInstance(Item::flintAndSteel, 1)));
    Pig* pig = arena.add(new Pig(&arena.level), 144.5f, 140.5f);
    Creeper* creeper = arena.add(new Creeper(&arena.level), 140.5f, 140.5f);
    player->interact(creeper);
    arena.tick(20);
    CHECK(creeper->isSwelling());
    const float swelling = creeper->getSwelling(1);

    creeper->hurt(hitBy(player), DeadlyDamage);
    CHECK_FALSE(creeper->isSwelling());
    arena.tick(10);
    CHECK(creeper->getSwelling(1) > 0);
    CHECK(creeper->getSwelling(1) < swelling);
    arena.tick(20);
    CHECK_FALSE(arena.has(creeper));
    CHECK(pig->health == pig->getMaxHealth());
}

TEST_CASE("Mobs know who threw a snowball or an egg at them") {
    MobArena arena;
    Player* player = arena.addPlayer(128.5f, 128.5f);
    Pig* pig = arena.add(new Pig(&arena.level), 131.5f, 128.5f);
    Pig* other = arena.add(new Pig(&arena.level), 131.5f, 140.5f);

    Snowball* snowball = new Snowball(&arena.level, player);
    snowball->onHit(HitResult(pig));
    CHECK(pig->getLastHurtByMob() == player);
    CHECK(pig->health == pig->getMaxHealth());
    CHECK_FALSE(other->getLastHurtByMob());
    delete snowball;
}

TEST_CASE("A hit forgets a mob that has left the level") {
    MobArena arena;
    Pig* pig = arena.add(new Pig(&arena.level), 128.5f, 128.5f);
    const HitResult hit(pig);
    CHECK(hit.getEntity(arena.level) == pig);

    pig->remove();
    arena.tick(1);
    CHECK_FALSE(arena.has(pig));
    CHECK(hit.isHit());
    CHECK_FALSE(hit.getEntity(arena.level));
    CHECK_FALSE(HitResult(128, Floor, 128, 1, Vec3()).getEntity(arena.level));
}

TEST_CASE("A hit that comes too soon does no damage but angers") {
    MobArena arena;
    Pig* attacker = arena.add(new Pig(&arena.level), 100.5f, 100.5f);
    Zombie* zombie = arena.add(new Zombie(&arena.level), 130.5f, 128.5f);
    zombie->hurt(DamageSource(DamageCause::Fall), 5);
    const int health = zombie->health;
    CHECK_FALSE(zombie->hurt(hitBy(attacker), 1));
    CHECK(zombie->health == health);
    CHECK(zombie->getLastHurtByMob() == attacker);
}

TEST_CASE("The blow of a player pushes a mob that fire or another mob hurt a moment ago") {
    MobArena arena;
    Player* player = arena.addPlayer(128.5f, 128.5f);
    Pig* other = arena.add(new Pig(&arena.level), 128.5f, 130.5f);
    const DamageSource fire(DamageCause::FireTick);
    for (const DamageSource& before : {fire, hitBy(other)}) {
        Pig* pig = arena.add(new Pig(&arena.level), 130.5f, 128.5f);
        arena.tick(2);
        pig->hurt(before, 1);
        const int health = pig->health;
        pig->xd = pig->zd = 0;
        CHECK(pig->hurt(hitBy(player), 4));
        CHECK(pig->xd > 0.3f);
        // The difference only
        CHECK(pig->health == health - 3);

        // Too soon after the last blow of the player
        pig->xd = 0;
        arena.level.tickEntities();
        pig->xd = 0;
        CHECK_FALSE(pig->hurt(hitBy(player), 4));
        CHECK(pig->xd == 0);
        pig->remove();
    }
}

TEST_CASE("The blow of a mob does not push one that fire hurt a moment ago") {
    MobArena arena;
    Pig* attacker = arena.add(new Pig(&arena.level), 128.5f, 128.5f);
    Pig* pig = arena.add(new Pig(&arena.level), 130.5f, 128.5f);
    arena.tick(2);
    pig->hurt(DamageSource(DamageCause::FireTick), 1);
    pig->xd = 0;
    pig->hurt(hitBy(attacker), 4);
    CHECK(pig->xd == 0);
}

TEST_CASE("Mobs forgive after three seconds") {
    MobArena arena;
    Player* player = arena.addPlayer(100.5f, 100.5f);
    Pig* pig = arena.add(new Pig(&arena.level), 130.5f, 128.5f);
    arena.tick(5);
    pig->hurt(hitBy(player), 1);
    arena.tick(55);
    CHECK(pig->getLastHurtByMob() == player);
    arena.tick(10);
    CHECK_FALSE(pig->getLastHurtByMob());
}

TEST_CASE("Healing stops at the full health of the mob") {
    MobArena arena;
    Pig pig(&arena.level);
    pig.health = 3;
    pig.heal(4);
    CHECK(pig.health == 7);
    pig.heal(100);
    CHECK(pig.health == pig.getMaxHealth());
}

TEST_CASE("A dying mob is silent") {
    MobArena arena;
    EffectCounter sounds(arena.level, "mob.zombie");
    for (int i = 0; i < 100; ++i) {
        Zombie* zombie = arena.add(new Zombie(&arena.level), 100.5f + i % 10 * 5, 100.5f + i / 10 * 5);
        zombie->hurt(DamageSource(DamageCause::Void), DeadlyDamage);
    }
    arena.tick(19);
    CHECK(sounds.count == 0);
}

TEST_CASE("Far from players only some monsters stay") {
    MobArena arena;
    Player* player = arena.addPlayer(20.5f, 20.5f);
    for (int difficulty : {(int)Difficulty::HARD, (int)Difficulty::NIGHTMARE}) {
        arena.level.difficulty = difficulty;
        Zombie* plain = arena.add(new Zombie(&arena.level), 110.5f, 150.5f);
        Zombie* hurt = arena.add(new Zombie(&arena.level), 120.5f, 150.5f);
        Zombie* kept = arena.add(new Zombie(&arena.level), 130.5f, 150.5f);
        hurt->hurt(hitBy(player), 1);
        kept->setPersistent();
        arena.tick(3);

        CHECK_FALSE(arena.has(plain));
        CHECK(arena.has(hurt) == (difficulty == Difficulty::NIGHTMARE));
        CHECK(arena.has(kept));
    }
}

TEST_CASE("A zombie lands its first hit after a second") {
    MobArena arena;
    Player* player = arena.addPlayer(128.5f, 128.5f);
    player->abilities.invulnerable = false;
    Zombie* zombie = arena.add(new Zombie(&arena.level), 129.3f, 128.5f);
    zombie->setTarget(player);
    int firstHit = 0;
    for (int tick = 1; tick <= 100 && firstHit == 0; ++tick) {
        arena.level.tickEntities();
        if (player->health < Player::MAX_HEALTH) firstHit = tick;
    }
    CHECK(firstHit >= 20);
    CHECK(firstHit <= 40);
}

TEST_CASE("A mob turns to a new target step by step") {
    MobArena arena;
    Player* player = arena.addPlayer(128.5f, 118.5f);
    // Faces away from the player
    Zombie* zombie = arena.add(new Zombie(&arena.level), 128.5f, 128.5f);
    arena.tick(1);
    zombie->moveTo(128.5f, Floor, 128.5f, 0, 0);
    zombie->setTarget(player);

    float largestTurn = 0, moved = 0;
    int ticksToTurn = 0;
    for (int tick = 1; tick <= 40; ++tick) {
        const float before = zombie->yRot;
        arena.level.tickEntities();
        largestTurn = std::fmax(largestTurn, std::fabs(Mth::wrapDegrees(zombie->yRot - before)));
        if (tick <= 8) moved = std::fmax(moved, std::fabs(zombie->z - 128.5f));
        if (ticksToTurn == 0 && std::fabs(Mth::wrapDegrees(zombie->yRot - 180)) < 20) ticksToTurn = tick;
    }
    CHECK(largestTurn < 31);
    CHECK(moved < 0.3f);
    CHECK(ticksToTurn >= 10);
    CHECK(ticksToTurn <= 25);
    CHECK(zombie->z < 127);
}

TEST_CASE("Two mobs get through a narrow way up") {
    MobArena arena;
    arena.fill(129, Floor, 96, 160, Floor + 1, 160, Tile::rock->id);
    arena.fill(129, Floor + 1, 96, 130, Floor + 4, 128, Tile::rock->id);
    arena.fill(129, Floor + 1, 129, 130, Floor + 4, 160, Tile::rock->id);

    int stuck = 0;
    for (int run = 0; run < 10; ++run) {
        Sheep* sheep[] = {new Sheep(&arena.level), new Sheep(&arena.level)};
        for (int i = 0; i < 2; ++i)
            arena.add(sheep[i], 125.5f + run * 0.05f, 127.4f + i * 1.8f);
        bool through = false;
        for (int tick = 0; tick < 600 && !through; ++tick) {
            if (tick % 10 == 0)
                for (Sheep* s : sheep)
                    s->getNavigation()->moveTo(135.5f, Floor + 1, 128.5f, 1.1f);
            arena.level.tickEntities();
            through = sheep[0]->x > 130.3f && sheep[1]->x > 130.3f;
        }
        if (!through) ++stuck;
        for (Sheep* s : sheep)
            s->remove();
        arena.tick(1);
    }
    CHECK(stuck == 0);
}

TEST_CASE("Guests hear of each blow of a mob once") {
    struct SwingRecorder : public IRakNetInstance {
        void send(Packet& packet) override {
            const AnimatePacket* animation = dynamic_cast<AnimatePacket*>(&packet);
            if (animation == nullptr) return;
            CHECK(animation->action == AnimatePacket::Swing);
            swings.push_back(animation->entityId);
        }
        std::vector<int> swings;
    };
    MobArena arena;
    SwingRecorder guests;
    arena.level.raknetInstance = &guests;
    Zombie* zombie = arena.add(new Zombie(&arena.level), 128.5f, 128.5f);
    Pig* pig = arena.add(new Pig(&arena.level), 129.5f, 128.5f);
    zombie->setTarget(pig);

    const int health = pig->health;
    for (int i = 0; i < 100 && pig->health == health; ++i)
        arena.tick(1);
    REQUIRE(pig->health < health);
    CHECK(guests.swings == std::vector<int>{zombie->entityId});
}

TEST_CASE("Mobs do not push a player, who pushes them") {
    MobArena arena;
    Player* player = arena.addPlayer(128.5f, 128.5f);
    Pig* pig = arena.add(new Pig(&arena.level), 128.9f, 128.5f);
    CHECK(player->isPushable());
    pig->aiStep();
    CHECK(player->xd == 0);

    Pig* dead = arena.add(new Pig(&arena.level), 140.9f, 128.5f);
    Pig* neighbour = arena.add(new Pig(&arena.level), 140.5f, 128.5f);
    dead->hurt(DamageSource(DamageCause::Void), DeadlyDamage);
    neighbour->xd = 0;
    dead->aiStep();
    CHECK(neighbour->xd == 0);
    CHECK_FALSE(dead->isPushable());
}
