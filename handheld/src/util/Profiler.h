#pragma once

// Zones for the Tracy profiler. They are empty unless the game is built with PEWIKU_TRACY (cmake/Tracy.cmake)
#ifdef TRACY_ENABLE
#include <tracy/Tracy.hpp>

/// Measures from here to the end of the block. The name is a string literal
#define PROFILE_ZONE(name) ZoneNamedN(TracyConcat(profileZone, __LINE__), name, true)
/// Stands once in the loop of the game, where a frame begins
#define PROFILE_FRAME() FrameMark
#else
#define PROFILE_ZONE(name) static_cast<void>(0)
#define PROFILE_FRAME() static_cast<void>(0)
#endif
