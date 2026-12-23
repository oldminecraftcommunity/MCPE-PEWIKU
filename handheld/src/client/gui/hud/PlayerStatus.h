#pragma once

#include "../GuiComponent.h"
#include "../../../util/Random.h"

class Minecraft;

// The health, the armor and the air of the player in the corner of the screen
class PlayerStatus : public GuiComponent
{
public:
    explicit PlayerStatus(Minecraft* minecraft) : minecraft(minecraft) {}

    void tick() { ++ticks; }
    void render();

private:
    void renderHearts();
    void renderArmor();
    void renderAir();

    Minecraft* const minecraft;
    Random random;
    unsigned int ticks = 0;
};
