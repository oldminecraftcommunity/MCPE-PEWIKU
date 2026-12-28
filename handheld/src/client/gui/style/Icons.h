#pragma once

#include "ControlState.h"
#include "Sheet.h"
#include "../IntRectangle.h"

class Minecraft;

struct Icon {
    enum Kind {
        White,   // takes the colour of a text and gets the same shadow
        Shaded,  // white with a drawn shadow, which takes the last row and the last column
        Colored, // gets lighter or darker
    };

    Sheet sheet;
    IntRectangle rect;
    Kind kind;
};

// A drawing stands in the middle of its square and can be made anew without the code; only the
// signs, which stand next to a text or an edge, have their sizes here.
namespace Icons {
constexpr Icon white(int column, int row) {
    return {Sheets::WhiteIcons, {16 * column, 16 * row, 16, 16}, Icon::White};
}
constexpr Icon sign(int column, int width, int height) {
    return {Sheets::WhiteIcons, {16 * column, 48, width, height}, Icon::White};
}
constexpr Icon colored(int column, int row) {
    return {Sheets::ColorIcons, {20 * column, 20 * row, 20, 20}, Icon::Colored};
}
constexpr Icon status(int column, int row) {
    return {Sheets::Status, {16 * column, 16 * row, 9, 9}, Icon::Colored};
}
constexpr Icon container(int column, int row, int width, int height) {
    return {Sheets::Containers, {24 * column, 24 * row, width, height}, Icon::Colored};
}

constexpr Icon Close = white(0, 0), Reset = white(1, 0), List = white(2, 0), Tabs = white(3, 0);
constexpr Icon Controls = white(0, 1), Sound = white(1, 1), Network = white(2, 1);
constexpr Icon Players = white(3, 1), Rules = white(4, 1), Message = white(5, 1);
constexpr Icon Shield = white(6, 1), Diamond = white(7, 1);
constexpr Icon Key = white(0, 2), Pause = white(1, 2), Chat = white(2, 2), Send = white(3, 2), Camera = white(4, 2);

constexpr Icon Next = sign(0, 5, 7), Down = sign(1, 7, 5), Lock = sign(2, 7, 8), PasswordDot = sign(3, 4, 4);
constexpr Icon Eye = sign(4, 11, 7), EyeClosed = sign(5, 11, 7);
constexpr Icon EyeLine = sign(6, 10, 10); // over EyeClosed, a pixel higher and to the right

constexpr Icon World = colored(0, 0), Graphics = colored(1, 0);
constexpr Icon Structures = colored(0, 1), Tools = colored(1, 1), FoodArmor = colored(2, 1);
constexpr Icon Decorations = colored(0, 2);

// Over the world. A heart has no outline and stands over the empty one; after a blow over the bright one, with what is
// lost between them.
constexpr Icon Heart = status(0, 0), HeartHalf = status(1, 0), HeartEmpty = status(2, 0);
constexpr Icon HeartEmptyBright = status(0, 3), HeartLost = status(1, 3), HeartLostHalf = status(2, 3);
constexpr Icon Armor = status(0, 1), ArmorHalf = status(1, 1), ArmorEmpty = status(2, 1);
constexpr Icon Air = status(0, 2), AirBurst = status(1, 2);

// The places of the armor, from the head to the feet
constexpr Icon EmptyArmor[] = {
    container(0, 0, 16, 16), container(1, 0, 16, 16), container(2, 0, 16, 16), container(3, 0, 16, 16)
};
// Of the furnace: what is left of the fuel and how much is ready
constexpr Icon Flames = container(0, 1, 14, 13), FlamesOut = container(1, 1, 14, 13);
constexpr Icon Arrow = container(0, 2, 22, 15), ArrowEmpty = container(1, 2, 22, 15);

// Of the original game
constexpr Icon Language = {Sheets::TouchGui, {224, 21, 19, 20}, Icon::Shaded};
constexpr Icon Edit = {Sheets::Gui, {182, 21, 11, 11}, Icon::Shaded};
constexpr Icon Delete = {Sheets::Gui, {182, 10, 11, 11}, Icon::Colored};

// With the colour multiplied
void draw(Minecraft* minecraft, const Icon& icon, float x, float y, int color = 0xffffffff, float scale = 1);
// A White one with the shadow of a text
void drawWithShadow(Minecraft* minecraft, const Icon& icon, float x, float y, int color, float scale = 1);
// Crossed out while something is hidden
void drawEye(Minecraft* minecraft, float x, float y, bool isOpen, int color);
// Only a part of the icon, in its place
void drawPart(Minecraft* minecraft, const Icon& icon, float x, float y, const IntRectangle& part);
// In the middle of a control, a pixel lower while it is down
void draw(Minecraft* minecraft, const Icon& icon, const IntRectangle& control, ControlState state, float scale = 1);
} // namespace Icons
