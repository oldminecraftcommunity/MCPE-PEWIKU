#include <doctest/doctest.h>

#include <chrono>
#include <string>
#include <vector>

#include "client/renderer/RebuildQueue.h"

namespace {

const Vec3 Camera(0, 0, 0);
constexpr std::chrono::seconds Enough(60);
constexpr std::chrono::seconds None(0);

class TestChunk
{
public:
    TestChunk(std::string& log, char name, float x, bool visible = true)
        : visible(visible), log(log), name(name), x(x) {}

    bool isBuilt() const { return built; }
    float distanceToSqr(const Vec3& point) const { return (x - point.x) * (x - point.x); }
    void rebuild() {
        log += name;
        built = true;
        change = ChunkChange::None;
    }

    bool visible;
    ChunkChange change = ChunkChange::None;

private:
    std::string& log;
    char name;
    float x;
    bool built = false;
};

} // namespace

TEST_CASE("Chunks are rebuilt by turns: the visible ones, then the nearest") {
    std::string log;
    std::vector<TestChunk> chunks = {
        {log, 'd', 90}, {log, 'f', 40, false}, {log, 'b', 50}, {log, 'e', 5, false}, {log, 'a', -10}, {log, 'c', -70},
    };
    RebuildQueue<TestChunk> queue;
    for (TestChunk& chunk : chunks)
        queue.add(chunk);

    const std::string order = "abcdef";
    for (size_t i = 1; i <= order.size(); ++i) {
        queue.rebuild(Camera, None);
        CHECK(log == order.substr(0, i));
    }
    queue.rebuild(Camera, None);
    CHECK(log == order);
}

TEST_CASE("All chunks that fit into the time are rebuilt together") {
    std::string log;
    std::vector<TestChunk> chunks = {{log, 'c', 90}, {log, 'a', 40}, {log, 'b', 50}};
    RebuildQueue<TestChunk> queue;
    for (TestChunk& chunk : chunks)
        queue.add(chunk);
    queue.rebuild(Camera, Enough);
    CHECK(log == "abc");
}

TEST_CASE("A chunk that changes near the camera does not wait") {
    std::string log;
    std::vector<TestChunk> chunks = {{log, 'a', 31}, {log, 'b', -20, false}, {log, 'c', 33}, {log, 'd', 34}};
    RebuildQueue<TestChunk> queue;
    for (TestChunk& chunk : chunks)
        queue.add(chunk);
    queue.rebuild(Camera, Enough);

    log.clear();
    for (TestChunk& chunk : chunks)
        queue.add(chunk);
    queue.rebuild(Camera, None);
    CHECK(log == "abc");
}

TEST_CASE("New light near the camera waits for its turn, new tiles do not") {
    std::string log;
    std::vector<TestChunk> chunks = {{log, 'a', 20}, {log, 'b', 5}, {log, 'c', 10}};
    RebuildQueue<TestChunk> queue;
    for (TestChunk& chunk : chunks)
        queue.add(chunk);
    queue.rebuild(Camera, Enough);

    log.clear();
    for (TestChunk& chunk : chunks)
        queue.add(chunk, ChunkChange::Light);
    queue.add(chunks[0], ChunkChange::Tiles);
    queue.add(chunks[0], ChunkChange::Light);
    queue.rebuild(Camera, None);
    CHECK(log == "ab");
    queue.rebuild(Camera, None);
    CHECK(log == "abc");
}

TEST_CASE("A chunk that changes twice is rebuilt once") {
    std::string log;
    TestChunk chunk(log, 'a', 0);
    RebuildQueue<TestChunk> queue;
    queue.add(chunk);
    queue.add(chunk);
    queue.rebuild(Camera, Enough);
    CHECK(log == "a");

    queue.add(chunk);
    queue.rebuild(Camera, Enough);
    CHECK(log == "aa");
}

TEST_CASE("For a picture all visible chunks are rebuilt, and the others wait") {
    std::string log;
    std::vector<TestChunk> chunks = {{log, 'a', 90}, {log, 'b', 10, false}, {log, 'c', 40}};
    RebuildQueue<TestChunk> queue;
    for (TestChunk& chunk : chunks)
        queue.add(chunk);
    queue.rebuildVisible();
    CHECK(log == "ac");
    queue.rebuild(Camera, Enough);
    CHECK(log == "acb");
}
