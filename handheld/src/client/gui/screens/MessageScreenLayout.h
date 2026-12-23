#pragma once

#include "../IntRectangle.h"

// The text, what a screen shows under it and a row of answers: one block in the middle of the screen
namespace MessageScreenLayout {

constexpr int MaxColumn = 260, SideMargin = 10;
constexpr int BodyGap = 12, AnswerGap = 16, ButtonGap = 8, MaxButtonWidth = 126;

struct Layout {
    IntRectangle text;
    IntRectangle body; // no height when there is nothing under the text
    int answerTop, answerLeft, answerWidth, answerHeight;

    IntRectangle answer(int index) const {
        return {answerLeft + index * (answerWidth + ButtonGap), answerTop, answerWidth, answerHeight};
    }
};

// The width of the text
inline int column(int width) {
    return width - 2 * SideMargin < MaxColumn ? width - 2 * SideMargin : MaxColumn;
}

inline Layout calculate(int width, int height, int textHeight, int bodyHeight, int answers, int answerHeight) {
    const int column = MessageScreenLayout::column(width);
    const int bodySpace = bodyHeight > 0 ? BodyGap + bodyHeight : 0;
    const int answerSpace = answers > 0 ? AnswerGap + answerHeight : 0;
    const int blockHeight = textHeight + bodySpace + answerSpace;
    const int top = height > blockHeight ? (height - blockHeight) / 2 : 0;
    const int left = (width - column) / 2;

    Layout layout;
    layout.text = {left, top, column, textHeight};
    layout.body = {left, top + textHeight + (bodyHeight > 0 ? BodyGap : 0), column, bodyHeight};
    layout.answerTop = layout.body.bottom() + AnswerGap;
    layout.answerHeight = answerHeight;
    const int count = answers > 0 ? answers : 1;
    const int fitting = (column - ButtonGap * (count - 1)) / count;
    layout.answerWidth = fitting < MaxButtonWidth ? fitting : MaxButtonWidth;
    layout.answerLeft = (width - count * layout.answerWidth - ButtonGap * (count - 1)) / 2;
    return layout;
}

} // namespace MessageScreenLayout
