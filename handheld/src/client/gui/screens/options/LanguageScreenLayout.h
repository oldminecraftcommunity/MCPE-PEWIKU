#pragma once

#include "../../IntRectangle.h"

namespace LanguageScreenLayout {

inline IntRectangle placeList(int width, int height, int headerHeight, int longestLabel) {
	const int listWidth = longestLabel + 10;
	return { (width - listWidth) / 2, headerHeight, listWidth, height - headerHeight };
}

}
