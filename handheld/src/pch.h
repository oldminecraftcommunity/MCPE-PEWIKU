// Precompiled header. The compiler parses these headers once per target instead of once per file;
// CMake includes this file first in every source file (target_precompile_headers, see CMakeLists.txt).
// Only headers that we do not edit belong here: a change to anything listed rebuilds the whole target,
// and a file that forgets an #include of something listed here still compiles (build with
// -DPEWIKU_PCH=OFF to catch that).
#pragma once

#ifdef _WIN32
// The same order as raknet/WindowsIncludes.h: WinSock2.h must come before windows.h.
#include <WinSock2.h>
#include <windows.h>
#include <Ws2tcpip.h>
#endif

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <format>
#include <functional>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

// RakNet, third-party code. world/level/storage/LevelData.h and RegionFile.h include BitStream.h, so
// these headers (and windows.h with them) reach most files of the game.
#include <raknet/BitStream.h>
#include <raknet/MessageIdentifiers.h>
#include <raknet/PacketPriority.h>
#include <raknet/RakNetTypes.h>
#include <raknet/RakString.h>
