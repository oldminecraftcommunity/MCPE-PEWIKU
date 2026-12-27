#pragma once

#include "../IntRectangle.h"

// The logo with a phrase over its corner and two lines of buttons as wide as it is
namespace StartMenuLayout {

constexpr int LogoWidth = 174, LogoHeight = 43;
constexpr int LargeHeight = 34, ButtonHeight = 26;
constexpr int LineGap = 3, ButtonGap = 2, Margin = 4;
// For Font::drawTransformed()
constexpr float SplashAngle = -16, SplashScale = 1.25f;

struct Layout {
    IntRectangle logo;
    int splashX, splashY; // the middle of the upper edge of the phrase
    int splashWidth;      // of the longest one, before it is scaled
    IntRectangle large;   // to continue the last world
    IntRectangle picture; // of that world, in the button
    int textX, nameY, worldY;
    IntRectangle play, settings;
    IntRectangle language;
    int versionY, copyrightY;
};

inline Layout calculate(int width, int height) {
    const int x = (width - LogoWidth) / 2, y = height / 2 - 13;
    const int pictureMargin = (LargeHeight - ButtonHeight) / 2;
    const int half = (LogoWidth - ButtonGap) / 2;

    Layout layout;
    layout.logo = {x, height / 12, LogoWidth, LogoHeight};
    layout.splashWidth = width < 320 ? width * 17 / 64 : 85;
    const int nearLogo = layout.logo.right() + 15, inWindow = width - Margin - layout.splashWidth * 5 / 8;
    layout.splashX = nearLogo < inWindow ? nearLogo : inWindow;
    layout.splashY = layout.logo.bottom() - 8;
    layout.large = {x, y, LogoWidth, LargeHeight};
    layout.picture = {x + pictureMargin, y + pictureMargin, ButtonHeight, ButtonHeight};
    layout.textX = layout.picture.right() + 7;
    layout.nameY = y + 7;
    layout.worldY = y + 19;
    const int secondY = layout.large.bottom() + LineGap;
    layout.play = {x, secondY, half, ButtonHeight};
    layout.settings = {x + half + ButtonGap, secondY, LogoWidth - half - ButtonGap, ButtonHeight};
    layout.language = {width - ButtonHeight - Margin, height - ButtonHeight - Margin, ButtonHeight, ButtonHeight};
    layout.versionY = height - 22;
    layout.copyrightY = height - 12;
    return layout;
}

} // namespace StartMenuLayout
