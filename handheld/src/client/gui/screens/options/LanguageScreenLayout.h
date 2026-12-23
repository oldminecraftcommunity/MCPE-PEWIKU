#pragma once

#include "../../components/form/FormLayout.h"

namespace LanguageScreenLayout {

inline IntRectangle placeList(int width, int height, int headerHeight, int longestLabel) {
    const int column = longestLabel + 10;
    return FormLayout::placeList(0, width, headerHeight, height, column, 0);
}

} // namespace LanguageScreenLayout
