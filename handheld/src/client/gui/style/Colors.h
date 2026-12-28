#pragma once

#include <cmath>

class AppPlatform;

enum class ColorFile { Common, Controls, Chat, Touch };

// A colour of the interface, ARGB. It is a square in a file of images/pewiku/gui/colors; README.md in images/pewiku/gui
// has the same names and tells what each colour is for.
struct ColorSquare {
    static constexpr int Size = 8; // the colour is taken from the middle

    ColorFile file;
    int column, row;

    operator int() const;
};

// colors/common.png
namespace Colors {
// When the game starts and after the textures are loaded again
void load(AppPlatform& platform);

constexpr int White = 0xffffffff;

constexpr ColorSquare square(int column, int row) {
    return {ColorFile::Common, column, row};
}

// Texts
constexpr ColorSquare Text = square(0, 0), Soft = square(1, 0), Dim = square(2, 0), Off = square(3, 0);
constexpr ColorSquare Missing = square(4, 0), Wrong = square(5, 0), OnGreen = square(6, 0), Banned = square(7, 0);
// Texts over a picture
constexpr ColorSquare Hint = square(0, 1), Version = square(1, 1), Count = square(2, 1);
constexpr ColorSquare ItemName = square(3, 1), Splash = square(4, 1);
// Surfaces
constexpr ColorSquare Header = square(0, 2), HeaderTop = square(1, 2), HeaderBottom = square(2, 2);
constexpr ColorSquare Ground = square(3, 2), ListBottom = square(4, 2), RowHover = square(6, 2);
// Lines
constexpr ColorSquare Line = square(0, 3), Section = square(1, 3);
constexpr ColorSquare GroupDark = square(2, 3), GroupLight = square(3, 3), GroupSide = square(4, 3);
constexpr ColorSquare TabTop = square(5, 3), TabLeft = square(6, 3), TabBottom = square(7, 3);
// Over the world
constexpr ColorSquare MenuShade = square(0, 4), ListShade = square(1, 4), QuestionShade = square(2, 4);
constexpr ColorSquare ListShadow = square(3, 4), MainMenuShade = square(4, 4);
// Special screens
constexpr ColorSquare DeathTop = square(0, 5), DeathBottom = square(1, 5), Sleep = square(2, 5);
constexpr ColorSquare SignTop = square(3, 5), SignBottom = square(4, 5);

inline int withOpacity(int color, float opacity) {
    return (int)((color >> 24 & 0xff) * opacity) << 24 | (color & 0xffffff);
}

// Opaque
inline int mix(int from, int to, float share) {
    const auto mixed = [&](int shift) {
        const int start = from >> shift & 0xff, end = to >> shift & 0xff;
        return (int)std::lround(start + (end - start) * share) << shift;
    };
    return 0xff000000 | mixed(16) | mixed(8) | mixed(0);
}
} // namespace Colors

// colors/controls.png
namespace ControlColors {
constexpr ColorSquare square(int column, int row) {
    return {ColorFile::Controls, column, row};
}

// Toggles and sliders
constexpr ColorSquare On = square(0, 0), OnTrack = square(1, 0), Off = square(2, 0), OffTrack = square(3, 0);
// The mark of one of several
constexpr ColorSquare Border = square(0, 1), ChosenBorder = square(1, 1);
// Scroll bars
constexpr ColorSquare Thumb = square(0, 2), RestingThumb = square(1, 2), Track = square(2, 2);
// Progress
constexpr ColorSquare Done = square(0, 3), DoneTrack = square(1, 3), MoveTrack = square(2, 3);
constexpr ColorSquare Drop = square(3, 3), DropSlot = square(4, 3);
// Marks
constexpr ColorSquare Badge = square(0, 4), Unread = square(1, 4), UnreadEdge = square(2, 4);
// How worn an item is: between these two, on a track between the other two
constexpr ColorSquare Whole = square(0, 5), Broken = square(1, 5);
constexpr ColorSquare WholeTrack = square(2, 5), BrokenTrack = square(3, 5);
} // namespace ControlColors

// colors/chat.png
namespace ChatColors {
constexpr ColorSquare square(int column, int row) {
    return {ColorFile::Chat, column, row};
}

// Of the players, ChatText::getColorIndex() chooses one
constexpr ColorSquare Names[] = {square(0, 0), square(1, 0), square(2, 0), square(3, 0),
                                 square(4, 0), square(5, 0), square(6, 0), square(7, 0)};
constexpr ColorSquare Server = square(0, 1), Game = square(1, 1);
// Behind the text
constexpr ColorSquare InGame = square(0, 2), Open = square(1, 2);
} // namespace ChatColors

// colors/touch.png
namespace TouchColors {
constexpr ColorSquare square(int column, int row) {
    return {ColorFile::Touch, column, row};
}

constexpr ColorSquare Plate = square(0, 0), Shade = square(1, 0), Knob = square(2, 0), KnobMiddle = square(3, 0);
} // namespace TouchColors
