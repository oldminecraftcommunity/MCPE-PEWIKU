#pragma once

#include "../../IntRectangle.h"

namespace PauseScreenLayout {

struct Layout {
    int titleY;
    IntRectangle column; // of the buttons
    int buttonStep;
    IntRectangle thirdPerson; // at the end of the row with the options
    IntRectangle players;

    IntRectangle button(int row) const { return {column.x, column.y + buttonStep * row, column.w, thirdPerson.h}; }
    IntRectangle options(int row) const {
        const IntRectangle whole = button(row);
        return {whole.x, whole.y, thirdPerson.x - 2 - whole.x, whole.h};
    }
    // Shortens the player list to free lines of text under it
    IntRectangle takeLinesUnderPlayers(int lines, int lineHeight) {
        const int gap = 4, linesHeight = lines * lineHeight;
        players.h -= linesHeight + gap;
        return {players.x, players.y + players.h + gap, players.w, linesHeight};
    }
};

// The title and the buttons are one block in the middle of the height
inline Layout calculate(int width, int height, int rows, int optionsRow) {
    const int buttonHeight = 26, titleHeight = 18, maxWidth = 190;
    const int unit = width / 20;
    const int columnWidth = unit * 8 < maxWidth ? unit * 8 : maxWidth;
    const int step = height >= 200 ? 32 : 30;
    const int columnHeight = step * rows - (step - buttonHeight);
    const int top = (height - titleHeight - columnHeight) / 2;

    Layout layout;
    layout.titleY = top;
    layout.column = {unit, top + titleHeight, columnWidth, columnHeight};
    layout.buttonStep = step;
    layout.thirdPerson = {
        unit + columnWidth - buttonHeight, layout.column.y + step * optionsRow, buttonHeight, buttonHeight
    };
    layout.players = {width - unit * 9, height / 10, unit * 8, height * 8 / 10};
    return layout;
}

} // namespace PauseScreenLayout
