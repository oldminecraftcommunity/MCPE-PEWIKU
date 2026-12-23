#include "ServerJoin.h"
#include "../ProgressScreen.h"
#include "../play/PlayScreen.h"
#include "../../../Minecraft.h"
#include "../../../../network/RakNetInstance.h"

std::string ServerJoin::describe(const PingedCompatibleServer& server) {
    const std::string address =
        std::string(server.address.ToString(false)) + ':' + std::to_string(server.address.GetPort());
    const std::string name = server.name.C_String();
    return name.empty() ? address : name + "  " + address;
}

void ServerJoin::start(Minecraft& minecraft, const PingedCompatibleServer& server) {
    // The play screen has started the search, and joining ends it
    if (!minecraft.isLookingForMultiplayer) minecraft.locateMultiplayer();
    minecraft.joinMultiplayer(server);
    minecraft.setScreen(new ProgressScreen(Loading::Purpose::Server, describe(server)));
}

bool ServerJoin::leave(Minecraft& minecraft) {
    return minecraft.closeLevel(false);
}

void ServerJoin::showServers(Minecraft& minecraft) {
    minecraft.setScreen(new PlayScreen(PlayScreen::Servers));
}
