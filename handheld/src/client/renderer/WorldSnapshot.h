#pragma once

#include <string>

class Minecraft;

// A small square picture of what the player sees, without the interface. The list of worlds shows it.
namespace WorldSnapshot {
const char* const FileName = "snapshot.png";

// False when the graphics card can't draw outside the window
bool take(Minecraft& minecraft, const std::string& path);
} // namespace WorldSnapshot
