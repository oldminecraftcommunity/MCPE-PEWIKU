#pragma once

#include "../IntRectangle.h"

// A question over a screen: a title, some lines, sometimes a field, and buttons. Over the keyboard of a phone it is
// tight, and when even that is too high, one text gives its place to the other.
namespace QuestionWindowLayout {

constexpr int Width = 224, WidthWithField = 244;
constexpr int SideMargin = 4; // to the edges of the screen, the least
constexpr int Padding = 8;    // around the lines, the field and the buttons
constexpr int ButtonGap = 4;
constexpr int TextHeight = 8, LineStep = 11, FieldHeight = 22;

struct Content {
    int lines;
    bool hasField;
    bool isError; // the lines are more important than the title
};

struct Layout {
    IntRectangle window;
    bool hasTitle, hasLines;
    int titleY, linesY;
    IntRectangle field; // without a height when there is none
    IntRectangle buttons;
};

struct Spaces {
    int aboveTitle, aboveLines, aboveField, aboveButtons, belowButtons;
    int buttonHeight;
};
constexpr Spaces Usual = {11, 9, 0, 7, 8, 24};
constexpr Spaces UsualWithField = {10, 7, 9, 8, 8, 24};
constexpr Spaces Tight = {6, 4, 5, 4, 6, 22};

constexpr int widest(int screenWidth, int width) {
    return screenWidth - 2 * SideMargin < width ? screenWidth - 2 * SideMargin : width;
}

/// @param visibleHeight Of the screen above the keyboard
inline Layout place(
    int screenWidth, int visibleHeight, int width, const Content& content, const Spaces& spaces, bool hasTitle,
    bool hasLines
) {
    Layout layout;
    layout.hasTitle = hasTitle;
    layout.hasLines = hasLines && content.lines > 0;
    int y = 0;
    const auto add = [&y](int space, int height) {
        const int top = y + space;
        y = top + height;
        return top;
    };
    layout.titleY = hasTitle ? add(spaces.aboveTitle, TextHeight) : 0;
    layout.linesY = 0;
    if (layout.hasLines)
        layout.linesY =
            add(hasTitle ? spaces.aboveLines : spaces.aboveTitle, LineStep * (content.lines - 1) + TextHeight);
    const int fieldY = content.hasField ? add(spaces.aboveField, FieldHeight) : y;
    const int buttonsY = add(spaces.aboveButtons, spaces.buttonHeight);
    const int height = y + spaces.belowButtons;

    const int x = (screenWidth - width) / 2, top = height < visibleHeight ? (visibleHeight - height) / 2 : 0;
    layout.window = {x, top, width, height};
    layout.titleY += top;
    layout.linesY += top;
    layout.field = {x + Padding, top + fieldY, width - 2 * Padding, content.hasField ? FieldHeight : 0};
    layout.buttons = {x + Padding, top + buttonsY, width - 2 * Padding, spaces.buttonHeight};
    return layout;
}

/// @param width Not wider than widest() says
inline Layout calculate(int screenWidth, int visibleHeight, int width, const Content& content) {
    const Spaces& spaces = content.hasField ? UsualWithField : Usual;
    const Layout usual = place(screenWidth, visibleHeight, width, content, spaces, true, true);
    if (usual.window.h <= visibleHeight) return usual;
    const Layout tight = place(screenWidth, visibleHeight, width, content, Tight, true, true);
    if (tight.window.h <= visibleHeight) return tight;
    return place(screenWidth, visibleHeight, width, content, Tight, !content.isError, content.isError);
}

} // namespace QuestionWindowLayout
