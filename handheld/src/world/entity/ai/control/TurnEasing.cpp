#include "TurnEasing.h"

#include "../../../../SharedConstants.h"
#include "../../../../util/Mth.h"

constexpr int Duration = SharedConstants::TicksPerSecond;
// In degrees a tick, so a turn around takes 15 ticks
constexpr float TurnGain = 3;
constexpr float MaxEasedTurn = 15;

TurnEasing::TurnEasing() : age(Duration) {}

void TurnEasing::start() {
    age = 0;
}

void TurnEasing::tick() {
    if (isActive()) ++age;
}

bool TurnEasing::isActive() const {
    return age < Duration;
}

float TurnEasing::limit(float maxTurn) const {
    if (!isActive()) return maxTurn;
    return Mth::Min(maxTurn, Mth::Min(TurnGain * age, MaxEasedTurn));
}

float TurnEasing::getWalkShare(float degreesLeft) const {
    if (!isActive()) return 1;
    return Mth::Max(Mth::cos(Mth::wrapDegrees(degreesLeft) * Mth::DEGRAD), 0.0f);
}
