#pragma once

class Minecraft;

// The player on the armor page, seen from a few blocks away
class PlayerFigure
{
public:
    PlayerFigure();

    /// @param x, feetY The middle of the figure and its feet, in points of the interface
    /// @param scale Points for one block
    void render(Minecraft* minecraft, float x, float feetY, float scale, float a) const;

private:
    double startTime;
};
