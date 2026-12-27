#pragma once

class Minecraft;

// The face of the skin, next to the name of a player
namespace PlayerFace {
constexpr int Size = 12, SizeInChat = 10;

void draw(Minecraft* minecraft, int x, int y, int size = Size, float opacity = 1);
} // namespace PlayerFace
