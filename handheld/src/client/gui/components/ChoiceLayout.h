#pragma once

#include "../IntRectangle.h"
#include <vector>

// How one of several shares a strip
namespace ChoiceLayout {

constexpr int LineHeight = 22, LineWithItems = 26;
constexpr int TextMargin = 3; // at both sides of a text, the least

struct Span {
    int x, width;
};

// Equal parts, or, when a text does not fit into its own, each one as wide as its text and an equal share of the
// rest. The rest is negative when all the texts together are too long: each one loses the same.
inline std::vector<Span> split(int x, int width, const std::vector<int>& textWidths) {
    const int count = (int)textWidths.size();
    int rest = width;
    bool fits = true;
    for (int text : textWidths) {
        rest -= text;
        fits = fits && text + 2 * TextMargin <= width / count;
    }
    std::vector<Span> parts;
    for (int i = 0; i < count; ++i) {
        const int share = fits ? width : rest;
        const int part = share * (i + 1) / count - share * i / count + (fits ? 0 : textWidths[i]);
        parts.push_back({x, part});
        x += part;
    }
    return parts;
}

// The same with a space between the parts, for buttons
inline std::vector<Span> split(int x, int width, const std::vector<int>& textWidths, int gap) {
    auto parts = split(x, width - gap * ((int)textWidths.size() - 1), textWidths);
    for (int i = 0; i < (int)parts.size(); ++i)
        parts[i].x += gap * i;
    return parts;
}

// Lines of equal places. A part takes one or more of them and goes to the next line when they are not left there.
struct Places {
    std::vector<IntRectangle> parts;
    IntRectangle whole; // up to the last used place
};

inline Places place(int x, int y, int width, int lineHeight, int columns, const std::vector<int>& spans) {
    Places result;
    int line = 0, column = 0, widest = 0;
    for (int span : spans) {
        if (column > 0 && column + span > columns) {
            ++line;
            column = 0;
        }
        const int left = width * column / columns;
        column += span;
        const int right = width * column / columns;
        result.parts.push_back({x + left, y + line * lineHeight, right - left, lineHeight});
        if (right > widest) widest = right;
    }
    result.whole = {x, y, widest, spans.empty() ? 0 : (line + 1) * lineHeight};
    return result;
}

} // namespace ChoiceLayout
