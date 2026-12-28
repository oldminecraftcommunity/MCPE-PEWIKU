#pragma once

#include "../../IntRectangle.h"
#include "../../components/ScrollListLayout.h"

// The open chat: the messages, the line to write under them and the eye in the corner
namespace ChatLayout {

constexpr int Margin = 4, ButtonSize = 22, ButtonGap = 3;
constexpr int FaceX = 7, TextX = 21;                // from the left edge, in the game too
constexpr int RightSpace = Margin + ButtonSize + 1; // the texts end before the eye, in the game too

// The lines of one message and what is between the messages
struct Steps {
    int line, group;
};
constexpr Steps InGame = {11, 3}, Open = {10, 2};

struct Layout {
    IntRectangle eye, hiddenNote;
    IntRectangle messages; // from edge to edge
    IntRectangle barTrack; // of the scroll bar, it does not go under the eye
    IntRectangle close, server, field, send;
    int newButtonRight, newButtonY;

    static constexpr int NewButtonHeight = 16;
    // The button says how many messages have come since the player scrolled up
    IntRectangle newButton(int textWidth) const {
        const int width = textWidth + 24;
        return {newButtonRight - width, newButtonY, width, NewButtonHeight};
    }
};

constexpr int textWidth(int width) {
    return width - TextX - RightSpace;
}

// Of the field, for TextField::wrap()
constexpr int maxFieldLines(int bottom) {
    return (bottom - 2 * Margin - ButtonSize) / Open.line + 1;
}

/// @param bottom Of the space above the keyboard
/// @param serverWidth Of the text of the switch that only the host has, 0 without it
/// @param noteWidth Of the text about a hidden chat
/// @param fieldHeight More for a text of several lines: the field grows upwards
inline Layout calculate(int width, int bottom, int serverWidth, int noteWidth, int fieldHeight = ButtonSize) {
    const int y = bottom - Margin - ButtonSize, right = width - Margin;
    const int fieldY = bottom - Margin - fieldHeight;
    Layout layout;
    layout.eye = {right - ButtonSize, Margin, ButtonSize, ButtonSize};
    layout.hiddenNote = {right - noteWidth - 10, layout.eye.bottom() + 3, noteWidth + 10, 12};
    layout.messages = {0, 0, width, fieldY - 3};
    const int underEye = layout.eye.bottom() + 1;
    layout.barTrack = ScrollListLayout::barTrack({0, underEye, width, layout.messages.bottom() - underEye});
    layout.close = {Margin, y, ButtonSize, ButtonSize};
    layout.send = {right - ButtonSize, y, ButtonSize, ButtonSize};
    int left = layout.close.right() + ButtonGap;
    const int switchWidth = serverWidth > 0 ? serverWidth + 12 : 0;
    layout.server = {left, y, switchWidth, ButtonSize};
    if (switchWidth > 0) left += switchWidth + ButtonGap;
    layout.field = {left, fieldY, layout.send.x - ButtonGap - left, fieldHeight};
    layout.newButtonRight = layout.eye.x - ButtonGap;
    layout.newButtonY = fieldY - ButtonGap - Layout::NewButtonHeight;
    return layout;
}

// Where the messages in the game begin: under the hearts and the air
constexpr int GameTop = 27;

// How many of the newest lines fit into the height. The space between two messages is not at the top.
struct Fitting {
    int first; // the line
    int height;
};

/// @param startsMessage Whether a line begins a group of messages, from the oldest one
template <class Lines> Fitting fitNewest(const Lines& startsMessage, int space, const Steps& steps) {
    Fitting result = {(int)startsMessage.size(), 0};
    bool hasSpaceBelow = false;
    while (result.first > 0) {
        const int needed = result.height + steps.line + (hasSpaceBelow ? steps.group : 0);
        if (needed > space) break;
        result.height = needed;
        hasSpaceBelow = startsMessage[--result.first];
    }
    return result;
}

} // namespace ChatLayout
