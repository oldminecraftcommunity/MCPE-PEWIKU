#pragma once

#include <string>

class Font;

// Numbers next to the icons of items, a half of the other texts in size. Positions are in pixels of the interface.
namespace SmallText {
float getWidth(Font& font, const std::string& text);
void draw(Font& font, const std::string& text, float x, float y, int color);

std::string formatCount(int count); // up to "99+"
// Draws nothing for a single item. The number of a thing that cannot be used here is as dark as the thing
void drawCount(Font& font, int count, float x, float y, bool isAllowed = true);
} // namespace SmallText
