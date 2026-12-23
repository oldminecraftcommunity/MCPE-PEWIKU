#include "TileCracks.h"

#include <algorithm>

// A zombie takes 24 ticks to the next stage
constexpr int KeepTicks = 40;

void TileCracks::add(const TilePos& pos, int stage) {
    for (Crack& crack : cracks) {
        if (!(crack.pos == pos)) continue;
        if (stage < crack.stage) return;
        crack.stage = stage;
        crack.ticksLeft = KeepTicks;
        return;
    }
    cracks.push_back(Crack{pos, stage, KeepTicks});
}

void TileCracks::tick() {
    for (Crack& crack : cracks)
        --crack.ticksLeft;
    cracks.erase(
        std::remove_if(cracks.begin(), cracks.end(), [](const Crack& crack) { return crack.ticksLeft <= 0; }),
        cracks.end()
    );
}

void TileCracks::clear() {
    cracks.clear();
}
