#include <doctest/doctest.h>

#include <format>
#include <memory>
#include <string>
#include <vector>

#include "Golden.h"
#include "MobArena.h"
#include "network/Packet.h"
#include "world/Facing.h"
#include "world/entity/animal/Pig.h"
#include "world/entity/animal/Sheep.h"
#include "world/entity/monster/Zombie.h"
#include "world/entity/player/Player.h"
#include "world/entity/projectile/Arrow.h"
#include "world/level/storage/LevelData.h"
#include "world/level/tile/Tile.h"
#include "world/level/tile/entity/SignTileEntity.h"
#include "world/level/tile/entity/TileEntity.h"

namespace {

struct Layout {
    int id;
    const char* name;
    // The sizes of the first fields, the rest of the bytes make one more
    std::vector<int> fields;
};

const Layout Layouts[] = {
    {PACKET_SETTIME, "SetTime", {4}},
    {PACKET_MOVEENTITY_POSROT, "MoveEntity", {4, 4, 4, 4, 4}},
    {PACKET_EXPLODE, "Explode", {4, 4, 4, 4, 4}},
    {PACKET_ENTITYEVENT, "EntityEvent", {4}},
    {PACKET_SETENTITYDATA, "SetEntityData", {4}},
    {PACKET_SETENTITYMOTION, "SetEntityMotion", {4, 2, 2}},
    {PACKET_SETENTITYLINK, "SetEntityLink", {4, 4}},
    {PACKET_SETHEALTH, "SetHealth", {}},
    {PACKET_ENTITYDATA, "EntityData", {2, 1, 2}},
};
const Layout Unknown = {0, "Unknown", {}};

const Layout& findLayout(int id) {
    for (const Layout& layout : Layouts)
        if (layout.id == id) return layout;
    return Unknown;
}

// The packets that the world itself sends, one line each
class PacketRecorder : public IRakNetInstance
{
public:
    void send(Packet& packet) override { record(packet); }
    void send(const RakNet::RakNetGUID&, Packet& packet) override { record(packet); }
    void send(Packet* packet) override { record(*std::unique_ptr<Packet>(packet)); }
    void send(const RakNet::RakNetGUID&, Packet* packet) override { record(*std::unique_ptr<Packet>(packet)); }

    std::string scene;
    int tick = 0;
    std::string text;

private:
    void record(Packet& packet) {
        RakNet::BitStream stream;
        packet.write(&stream);
        const unsigned char* bytes = stream.GetData();
        const int size = (int)stream.GetNumberOfBytesUsed();

        const Layout& layout = findLayout(bytes[0] - ID_USER_PACKET_ENUM);
        text += std::format("{} tick={} {} {:02x}", scene, tick, layout.name, bytes[0]);
        int at = 1;
        for (const int field : layout.fields) {
            text += ' ';
            for (int i = 0; i < field && at < size; ++i)
                text += std::format("{:02x}", bytes[at++]);
        }
        if (at < size) text += ' ';
        while (at < size)
            text += std::format("{:02x}", bytes[at++]);
        text += '\n';
    }
};

struct EntityRandom : Entity {
    static void setSeed(long seed) { sharedRandom.setSeed(seed); }
};

// Without goals a mob neither wanders nor looks around
template <class T> struct Still : T {
    using T::T;
    void newServerAiStep() override {}
};

// An arena whose numbers and random values are the same in every run
struct Scene : MobArena {
    Scene(PacketRecorder& recorder, const char* name) : recorder(recorder) {
        recorder.scene = name;
        recorder.tick = 0;
        Entity::entityCounter = 1000;
        EntityRandom::setSeed(1);
        level.random.setSeed(1);
        // The spawner counts its ticks over all levels
        level.getLevelData()->setSpawnMobs(false);
        level.raknetInstance = &recorder;
    }
    ~Scene() { level.raknetInstance = &network; }

    template <class T> T* spawn(float x, float y, float z) {
        T* mob = new T(&level);
        mob->random.setSeed(1);
        return add(mob, x, y, z);
    }
    template <class T> T* spawn(float x, float z) { return spawn<T>(x, (float)Floor, z); }

    Player* spawnPlayer(float x, float z) {
        Player* player = addPlayer(x, z);
        player->random.setSeed(1);
        return player;
    }

    void step(int ticks) {
        for (int i = 0; i < ticks; ++i) {
            ++recorder.tick;
            level.tickEntities();
            level.tick();
        }
    }

    PacketRecorder& recorder;
};

void fall(PacketRecorder& recorder) {
    Scene scene(recorder, "fall");
    scene.spawn<Still<Pig>>(128.5f, Floor + 3.0f, 128.5f);
    scene.step(50);
}

// With a player near, a mob sends its moves twice as often
void hit(PacketRecorder& recorder) {
    Scene scene(recorder, "hit");
    scene.spawnPlayer(128.5f, 140.5f);
    Pig* attacker = scene.spawn<Still<Pig>>(128.5f, 128.5f);
    Pig* pig = scene.spawn<Still<Pig>>(130.5f, 128.5f);
    scene.step(5);
    pig->hurt(hitBy(attacker), 3);
    scene.step(20);
}

void death(PacketRecorder& recorder) {
    Scene scene(recorder, "death");
    Pig* attacker = scene.spawn<Still<Pig>>(128.5f, 128.5f);
    Pig* pig = scene.spawn<Still<Pig>>(130.5f, 128.5f);
    scene.step(2);
    pig->hurt(hitBy(attacker), DeadlyDamage);
    scene.step(25);
    CHECK_FALSE(scene.has(pig));
}

void arrows(PacketRecorder& recorder) {
    Scene scene(recorder, "arrow");
    Pig* pig = scene.spawn<Still<Pig>>(130.5f, 128.5f);
    auto shoot = [&scene] {
        Arrow* arrow = new Arrow(&scene.level, 128.5f, Floor + 0.5f, 128.5f);
        arrow->xd = 3;
        scene.level.addEntity(arrow);
        return arrow;
    };
    Arrow* first = shoot();
    scene.step(1);
    CHECK_FALSE(scene.has(first));
    CHECK(pig->health < pig->getMaxHealth());
    Arrow* second = shoot();
    scene.step(5);
    CHECK(scene.has(second));
}

void explosion(PacketRecorder& recorder) {
    Scene scene(recorder, "explosion");
    scene.spawn<Still<Pig>>(130.5f, 128.5f);
    scene.step(2);
    scene.level.explode(nullptr, 128.5f, Floor + 0.5f, 128.5f, 2);
    scene.step(20);
}

void timeOfDay(PacketRecorder& recorder) {
    Scene scene(recorder, "time");
    scene.level.setTime(250);
    scene.step(10);
    scene.level.setTime(510);
    scene.step(3);
}

void nightMode(PacketRecorder& recorder) {
    Scene scene(recorder, "night");
    scene.level.setNightMode(true);
    scene.level.setTime(Level::MIDDLE_OF_NIGHT_TIME - 60);
    scene.step(5);
    // Less than one step short of the middle of the night
    scene.level.setTime(Level::MIDDLE_OF_NIGHT_TIME - 10);
    scene.step(2);
}

void riding(PacketRecorder& recorder) {
    Scene scene(recorder, "riding");
    Pig* mount = scene.spawn<Still<Pig>>(128.5f, 128.5f);
    Pig* rider = scene.spawn<Still<Pig>>(130.5f, 128.5f);
    scene.step(2);
    rider->startRiding(*mount);
    scene.step(5);
    mount->xd = 0.4f;
    scene.step(10);
    rider->stopRiding();
    scene.step(20);
}

void wool(PacketRecorder& recorder) {
    Scene scene(recorder, "wool");
    Sheep* sheep = scene.spawn<Still<Sheep>>(128.5f, 128.5f);
    scene.step(2);
    sheep->setSheared(true);
    scene.step(2);
    sheep->setColor(14);
    scene.step(2);
}

void mobData(PacketRecorder& recorder) {
    Scene scene(recorder, "data");
    Pig* burning = scene.spawn<Still<Pig>>(120.5f, 128.5f);
    Zombie* zombie = scene.spawn<Still<Zombie>>(128.5f, 128.5f);
    Pig* young = scene.spawn<Still<Pig>>(136.5f, 128.5f);
    scene.step(2);
    burning->setOnFire(2);
    zombie->setBaby(true);
    young->setAge(-30);
    scene.step(45);
}

void sleeping(PacketRecorder& recorder) {
    Scene scene(recorder, "sleep");
    scene.level.setTileNoUpdate(128, Floor, 128, Tile::bed->id);
    Player* player = scene.spawnPlayer(129.5f, 128.5f);
    player->health = 10;
    scene.step(2);
    REQUIRE(player->startSleepInBed(128, Floor, 128) == 0);
    scene.step(105);
    CHECK_FALSE(player->isSleeping());
}

// Sent as the server does when a guest gets the chunk or the tile changes
void sendTileEntity(Scene& scene, int x, int z) {
    TileEntity* tileEntity = scene.level.getTileEntity(x, Floor, z);
    REQUIRE(tileEntity);
    scene.recorder.send(tileEntity->getUpdatePacket());
}

void tileEntities(PacketRecorder& recorder) {
    Scene scene(recorder, "tile");
    scene.level.setTile(128, Floor, 128, Tile::sign->id);
    auto* sign = static_cast<SignTileEntity*>(scene.level.getTileEntity(128, Floor, 128));
    REQUIRE(sign);
    sign->messages[0] = "Pewiku";
    sign->messages[3] = "0.8.1";
    sendTileEntity(scene, 128, 128);

    // Two chests that face the same way join into a pair
    for (int x : {132, 133}) {
        scene.level.setTile(x, Floor, 128, Tile::chest->id);
        scene.level.setData(x, Floor, 128, Facing::NORTH);
    }
    sendTileEntity(scene, 132, 128);
    sendTileEntity(scene, 133, 128);
}

} // namespace

TEST_CASE("The packets that the world sends match their golden file") {
    PacketRecorder recorder;
    for (auto scene :
         {fall, hit, death, arrows, explosion, timeOfDay, nightMode, riding, wool, mobData, sleeping, tileEntities}) {
        const std::size_t before = recorder.text.size();
        scene(recorder);
        CAPTURE(recorder.scene);
        CHECK(recorder.text.size() > before);
    }
    checkGolden("world-packets", recorder.text);
}
