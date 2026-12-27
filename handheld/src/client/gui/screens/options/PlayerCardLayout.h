#pragma once

#include "../../IntRectangle.h"

// The content of an opened player: the modes on the left, the actions on the right, the rights of an operator below.
// In a narrow window the actions stand under the modes.
namespace PlayerCardLayout {

constexpr int Padding = 8, Gap = 4;
constexpr int CaptionHeight = 8, ModeHeight = 16, ButtonHeight = 22;
constexpr int NoteLineHeight = 10;
constexpr int ModesWidth = 88;
constexpr int NarrowestActions = 140;

enum class Bottom {
    Nothing,
    Operator,          // a switch
    OperatorAndButton, // the button resets the password
    Note,              // a text
};

struct Layout {
    IntRectangle modes; // without their caption
    IntRectangle actions;
    IntRectangle operatorSwitch, operatorButton, note; // only what the bottom has
    int height;

    IntRectangle mode(int index) const { return {modes.x, modes.y + ModeHeight * index, modes.w, ModeHeight}; }
    // The buttons of one row share its width
    IntRectangle actionRow(int index) const {
        return {actions.x, actions.y + (ButtonHeight + Gap) * index, actions.w, ButtonHeight};
    }
};

/// @param noteLines Of the text at the bottom
inline Layout calculate(int x, int y, int width, int modes, int actionRows, Bottom bottom, int noteLines = 1) {
    const int left = x + Padding, inside = width - 2 * Padding;
    const int modesHeight = ModeHeight * modes;
    const int actionsHeight = actionRows > 0 ? (ButtonHeight + Gap) * actionRows - Gap : 0;
    const bool isWide = inside - ModesWidth - Padding >= NarrowestActions;
    const int top = y + Padding + CaptionHeight + Gap;

    Layout layout = {};
    int end;
    if (isWide) {
        layout.modes = {left, top, ModesWidth, modesHeight};
        const int actionsX = left + ModesWidth + Padding;
        layout.actions = {actionsX, top, left + inside - actionsX, actionsHeight};
        // Two rows of buttons are as high as three modes
        end = top + (modesHeight > actionsHeight ? modesHeight : actionsHeight);
    } else {
        layout.modes = {left, top, inside, modesHeight};
        layout.actions = {left, layout.modes.bottom() + Padding + CaptionHeight + Gap, inside, actionsHeight};
        end = layout.actions.bottom();
    }
    if (bottom == Bottom::Operator || bottom == Bottom::OperatorAndButton) {
        layout.operatorSwitch = {left, end + Gap, isWide ? ModesWidth : inside, ButtonHeight};
        end = layout.operatorSwitch.bottom();
    }
    if (bottom == Bottom::OperatorAndButton) {
        const int buttonY = isWide ? layout.operatorSwitch.y : end + Gap;
        layout.operatorButton = {layout.actions.x, buttonY, layout.actions.w, ButtonHeight};
        end = layout.operatorButton.bottom();
    }
    if (bottom == Bottom::Note) {
        layout.note = {left, end + Gap, inside, NoteLineHeight * noteLines + Gap};
        end = layout.note.bottom();
    }
    layout.height = end + Padding - y;
    return layout;
}

} // namespace PlayerCardLayout
