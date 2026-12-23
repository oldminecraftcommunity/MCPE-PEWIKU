#include <doctest/doctest.h>

#include <memory>

#include "world/level/pathfinder/NodeTable.h"

TEST_CASE("A place on the way has one node") {
    std::unique_ptr<NodeTable> nodes(new NodeTable());
    Node* node = nodes->get(200, 64, 17);
    REQUIRE(node);
    CHECK(node->x == 200);
    CHECK(node->y == 64);
    CHECK(node->z == 17);

    for (int x = 0; x < 20; ++x)
        for (int z = 0; z < 20; ++z)
            CHECK(nodes->get(x, 70, z) != node);
    CHECK(nodes->get(200, 64, 17) == node);
    CHECK(nodes->get(5, 70, 6) != nodes->get(6, 70, 5));
}

TEST_CASE("A cleared node table forgets its nodes") {
    std::unique_ptr<NodeTable> nodes(new NodeTable());
    for (int round = 0; round < 3; ++round) {
        for (int i = 0; i < 2000; ++i) {
            Node* node = nodes->get(i % 50, 60 + i / 2500, i / 50);
            CHECK_FALSE(node->closed);
            node->closed = true;
        }
        nodes->clear();
    }
}
