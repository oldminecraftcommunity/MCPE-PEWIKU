#pragma once

#include "../../IntRectangle.h"

// The buttons on the left and the players on the right, both under their titles, in the middle of the screen. The list is
// as wide and as high as the buttons. It grows down when the players do not fit, and a small interface has room for two
// players beside each other.
namespace PauseScreenLayout {

constexpr int ButtonHeight = 26, ButtonGap = 2;
constexpr int TitleSpace = 18, TitleY = 4;
constexpr int PlayerHeight = 16, ListPadding = 3; // above the first player and under the last one
constexpr int NarrowestPlayer = 100, WidestPlayer = 128; // beside another one
constexpr int NoteGap = 4;

struct Layout {
    int titleY;
    IntRectangle column; // of the buttons
    int step;
    IntRectangle thirdPerson; // at the end of the row with the settings
    IntRectangle players;     // the frame
    int playerColumns;
    IntRectangle notes;       // the lines about the port, without a height when there are none

    IntRectangle button(int row) const { return {column.x, column.y + step * row, column.w, ButtonHeight}; }
    IntRectangle settings(int row) const {
        const IntRectangle whole = button(row);
        return {whole.x, whole.y, thirdPerson.x - ButtonGap - whole.x, whole.h};
    }
};

/// @param isSmall The player has chosen the smaller interface
inline Layout
calculate(int width, int height, int rows, int settingsRow, int players, int notesHeight, bool isSmall = false) {
    constexpr int Widest = 160, Margin = 8, NarrowWindow = 280;
    // The texts of the buttons need the space of the margins in a narrow window
    const bool isNarrow = width < NarrowWindow;
    const int wanted = isNarrow ? (width - 3 * Margin) / 2 : width * 2 / 5;
    const int columnWidth = wanted < Widest ? wanted : Widest;
    const int between = isNarrow ? Margin : columnWidth / 4 < 32 ? columnWidth / 4 : 32;
    const int spare = width - 2 * Margin - columnWidth - between;
    const bool hasTwoColumns = isSmall && spare >= 2 * NarrowestPlayer;
    const int listWidth = !hasTwoColumns ? columnWidth : spare < 2 * WidestPlayer ? spare : 2 * WidestPlayer;
    const int side = (width - columnWidth - between - listWidth) / 2;
    const int step = height >= 200 ? 32 : 30;
    const int columnHeight = step * rows - (step - ButtonHeight);
    const int top = (height - TitleSpace - columnHeight) / 2;

    Layout layout;
    layout.titleY = top + TitleY;
    layout.column = {side, top + TitleSpace, columnWidth, columnHeight};
    layout.step = step;
    layout.thirdPerson = {
        layout.column.right() - ButtonHeight, layout.column.y + step * settingsRow, ButtonHeight, ButtonHeight
    };

    const int noteSpace = notesHeight > 0 ? NoteGap + notesHeight : 0;
    const int highest = height - Margin - noteSpace - layout.column.y;
    layout.playerColumns = hasTwoColumns ? 2 : 1;
    const int lines = (players + layout.playerColumns - 1) / layout.playerColumns;
    int listHeight = PlayerHeight * lines + 2 * ListPadding;
    if (listHeight < columnHeight) listHeight = columnHeight;
    if (listHeight > highest) listHeight = highest;
    layout.players = {layout.column.right() + between, layout.column.y, listWidth, listHeight};
    layout.notes = {
        layout.players.x, layout.players.bottom() + (notesHeight > 0 ? NoteGap : 0), listWidth, notesHeight
    };
    return layout;
}

} // namespace PauseScreenLayout
