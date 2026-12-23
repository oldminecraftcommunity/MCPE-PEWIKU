#include "MovementBuffer.h"

#include <algorithm>

namespace {

float wrapDegrees(float degrees) {
    while (degrees < -180)
        degrees += 360;
    while (degrees >= 180)
        degrees -= 360;
    return degrees;
}

} // namespace

bool MovementBuffer::add(double time, const State& state) {
    if (!moves.empty()) {
        Move& last = moves.back();
        const float dx = state.x - last.state.x, dy = state.y - last.state.y, dz = state.z - last.state.z;
        if (dx * dx + dy * dy + dz * dz > MaxStep * MaxStep) {
            clear();
            moves.push_back({time, state});
            return false;
        }
        const double gap = time - last.time;
        if (gap > MaxGap) {
            // It stood there until just before this move
            const State still = last.state;
            moves.push_back({time - (std::max)(MinDelay, delay - DelayMargin), still});
        } else {
            addGap(gap);
        }
    }
    moves.push_back({time, state});

    // The shown time is never older than time - MaxDelay, so only the last move before it is needed
    while (moves.size() > 1 && moves[1].time <= time - MaxDelay)
        moves.pop_front();
    while (moves.size() > MaxMoves)
        moves.pop_front();
    return true;
}

bool MovementBuffer::get(double time, State& state) const {
    if (moves.empty()) return false;

    const double shown = time - delay;
    const Move& last = moves.back();
    if (shown >= last.time) {
        if (shown - last.time > MaxGap) return false;
        state = last.state;
        return true;
    }
    if (shown <= moves.front().time) {
        state = moves.front().state;
        return true;
    }

    size_t next = 1;
    while (moves[next].time < shown)
        next++;
    const Move& a = moves[next - 1];
    const Move& b = moves[next];
    const double span = b.time - a.time;
    const float f = span > 0 ? float((shown - a.time) / span) : 1.0f;
    state.x = a.state.x + (b.state.x - a.state.x) * f;
    state.y = a.state.y + (b.state.y - a.state.y) * f;
    state.z = a.state.z + (b.state.z - a.state.z) * f;
    state.yRot = a.state.yRot + wrapDegrees(b.state.yRot - a.state.yRot) * f;
    state.xRot = a.state.xRot + (b.state.xRot - a.state.xRot) * f;
    return true;
}

void MovementBuffer::clear() {
    moves.clear();
}

void MovementBuffer::addGap(double gap) {
    gaps[nextGap] = gap;
    nextGap = (nextGap + 1) % GapCount;
    gapCount = (std::min)(gapCount + 1, GapCount);

    double longest = 0;
    for (int i = 0; i < gapCount; i++)
        longest = (std::max)(longest, gaps[i]);
    const double wanted = (std::min)(MaxDelay, (std::max)(MinDelay, longest + DelayMargin));
    // Growing at once keeps moves from running out; shrinking slowly keeps the shown time from jumping
    if (wanted > delay)
        delay = wanted;
    else
        delay += (wanted - delay) * 0.2;
}
