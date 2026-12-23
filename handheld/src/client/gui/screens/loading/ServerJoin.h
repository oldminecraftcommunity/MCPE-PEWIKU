#pragma once

#include <string>

class Minecraft;
struct PingedCompatibleServer;

// Joining a server from the menu and going back there
namespace ServerJoin {
// The name and the address, or the address alone
std::string describe(const PingedCompatibleServer& server);

// Connects and shows the progress
void start(Minecraft& minecraft, const PingedCompatibleServer& server);
// Ends the connection and the world of the server; false while that world is being built
bool leave(Minecraft& minecraft);
void showServers(Minecraft& minecraft);
} // namespace ServerJoin
