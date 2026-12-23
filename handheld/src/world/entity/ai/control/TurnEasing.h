#ifndef NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__TurnEasing_H__
#define NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__TurnEasing_H__

// The first second after a mob notices a target: it turns ever faster instead of at once,
// and walks no faster than it already faces its way. 0.12 turns at full speed
class TurnEasing
{
public:
    TurnEasing();

    void start();
    void tick();

    // The turn of this tick, at most maxTurn degrees
    float limit(float maxTurn) const;
    // The share of the walking speed with so many degrees left to turn
    float getWalkShare(float degreesLeft) const;

private:
    bool isActive() const;

    int age;
};

#endif /*NET_MINECRAFT_WORLD_ENTITY_AI_CONTROL__TurnEasing_H__*/
