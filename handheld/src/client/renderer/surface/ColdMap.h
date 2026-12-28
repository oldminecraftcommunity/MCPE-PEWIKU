#pragma once

#include <array>
#include <vector>

class Level;

// How cold a world is at each place. Snow falls where the temperature is below a half, higher up a bit sooner.
class ColdMap
{
public:
    explicit ColdMap(Level* level);

    // 0 where no snow lies, a half at its border, 1 well inside. border: how wide the change is, as a difference of
    // temperatures; shift: moves it outwards
    float get(int x, int y, int z, float border, float shift = 0);

private:
    // Squares of columns, calculated when they are asked for
    static constexpr int SquareSize = 16;
    static constexpr int Squares = 17;
    static constexpr int Size = SquareSize * Squares;

    float getTemperature(int x, int z);

    Level* level;
    std::vector<float> temperatures;
    std::array<bool, Squares * Squares> isKnown{};
};
