#include <doctest/doctest.h>

#include "network/NearChunks.h"

namespace {
const int Width = 16;

struct World {
    bool received[Width * Width] = {};

    void receive(int x, int z) { received[x * Width + z] = true; }
};
} // namespace

TEST_CASE("NearChunks counts the 3x3 chunks around the player") {
    World world;
    NearChunks::Count around = NearChunks::count(world.received, Width, 5, 9);
    CHECK(around.total == 9);
    CHECK(around.received == 0);

    world.receive(5, 9);
    world.receive(4, 8);
    world.receive(6, 10);
    world.receive(7, 9); // two chunks away
    around = NearChunks::count(world.received, Width, 5, 9);
    CHECK(around.received == 3);
}

TEST_CASE("NearChunks leaves out the chunks outside the world") {
    World world;
    CHECK(NearChunks::count(world.received, Width, 0, 0).total == 4);
    CHECK(NearChunks::count(world.received, Width, 15, 7).total == 6);
    CHECK(NearChunks::count(world.received, Width, -5, 3).total == 0);
}
