#pragma once

#include <algorithm>
#include <chrono>
#include <vector>

#include "../../world/phys/Vec3.h"

// What is new in a chunk since it was built
enum class ChunkChange { None, Light, Tiles };

// Chunks that have changed since they were built. T is Chunk, and the tests have a simpler one.
template <typename T> class RebuildQueue
{
public:
    using Clock = std::chrono::steady_clock;

    void add(T& chunk, ChunkChange change = ChunkChange::Tiles) {
        if (chunk.change == ChunkChange::None) chunks.push_back(&chunk);
        chunk.change = (std::max)(chunk.change, change);
    }

    void clear() { chunks.clear(); }

    // Chunks whose tiles change near the camera are rebuilt at once: one without its neighbour would show a hole for a
    // frame. The others take turns, the visible and the nearest first: at least one, and as many as fit into the time.
    void rebuild(const Vec3& camera, Clock::duration time) {
        const auto start = Clock::now();
        std::erase_if(chunks, [&](T* chunk) {
            const bool isUrgent = chunk->change == ChunkChange::Tiles && chunk->isBuilt() &&
                                  chunk->distanceToSqr(camera) < NearDistance * NearDistance;
            if (isUrgent) chunk->rebuild();
            return isUrgent;
        });

        const auto isLater = [&](const T* a, const T* b) {
            if (a->visible != b->visible) return b->visible;
            return a->distanceToSqr(camera) > b->distanceToSqr(camera);
        };
        std::ranges::make_heap(chunks, isLater);
        while (!chunks.empty()) {
            std::ranges::pop_heap(chunks, isLater);
            chunks.back()->rebuild();
            chunks.pop_back();
            if (Clock::now() - start >= time) return;
        }
    }

    void rebuildVisible() {
        std::erase_if(chunks, [](T* chunk) {
            if (chunk->visible) chunk->rebuild();
            return chunk->visible;
        });
    }

private:
    static constexpr float NearDistance = 32;

    std::vector<T*> chunks;
};
