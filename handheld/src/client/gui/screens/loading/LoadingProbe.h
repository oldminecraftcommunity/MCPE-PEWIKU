#pragma once

#include "LoadingState.h"

class Minecraft;

namespace LoadingProbe {
// Where the game is now in opening a world or joining a server
Loading::State read(Minecraft& minecraft);
} // namespace LoadingProbe
