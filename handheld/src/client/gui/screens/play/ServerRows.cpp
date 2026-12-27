#include "ServerRows.h"
#include "PlayListText.h"
#include "PlayScreen.h"
#include "../loading/ServerJoin.h"
#include "../../components/QuestionWindow.h"
#include "../../style/Colors.h"
#include "../../../Minecraft.h"
#include "../../../renderer/Textures.h"

void ServerRow::renderAntenna(Minecraft* minecraft, bool isOnline) {
    const int frame = isOnline ? 2 - ticks / 4 % 3 : 0;
    const IntRectangle area = getPictureArea();
    const float light = isOnline ? 1.0f : 0.5f;
    minecraft->textures->loadAndBindTexture(Sheets::Sprites.name);
    glColor4f2(light, light, light, 1);
    // blit counts in parts of 256, and the sheet is two times smaller
    blit(area.x + 1, area.y + 1, 192, frame * 24, 24, 24, 24, 24);
    glColor4f2(1, 1, 1, 1);
}

std::string ServerRow::getStatus(const PingedCompatibleServer& server) {
    const std::string latency = PlayListText::withNumber("playscreen.latency", server.latency);
    if (server.players < 0) return latency;
    return std::to_string(server.players) + '/' + std::to_string(server.maxPlayers) + "   " + latency;
}

LanServerRow::LanServerRow(Minecraft* minecraft, const PingedCompatibleServer& server) : server(server) {
    onClick = [this, minecraft] { ServerJoin::start(*minecraft, this->server); };
}

void LanServerRow::renderFace(Minecraft* minecraft, ControlState) {
    renderAntenna(minecraft, true);
    drawLine(minecraft->font, 0, server.name.C_String(), Colors::White, getStatus(server));
    drawLine(
        minecraft->font, 1, I18n::get("playscreen.localNetwork") + "  " + server.address.ToString(false), Colors::Dim
    );
}

SavedServerRow::SavedServerRow(
    Minecraft* minecraft, const ServerBrowser& browser, const ServerBrowser::SavedServer& saved
)
    : browser(browser), saved(saved) {
    onClick = [this, minecraft] {
        const RakNet::SystemAddress* address = this->saved.lookup.getAddress();
        if (!address) return;
        PingedCompatibleServer server;
        server.name = this->saved.server.name.c_str();
        server.address = *address;
        ServerJoin::start(*minecraft, server);
    };
    addDetail(Icons::Delete, [this, minecraft] {
        const ExternalServer& server = this->saved.server;
        askQuestion(
            *minecraft->screen, I18n::get("selectServer.deleteQuestion"), "'" + server.name + "'",
            I18n::get("createWorldScreen.delete"), ButtonColor::Red, [minecraft, id = server.id] {
                minecraft->externalServers.remove(id);
                minecraft->setScreen(new PlayScreen(PlayScreen::Servers));
            }
        );
    });
}

void SavedServerRow::renderFace(Minecraft* minecraft, ControlState) {
    static const char* const searching[] = {"O o o", "o O o", "o o O", "o O o"};
    const PingedCompatibleServer* answer = browser.getAnswer(saved);
    const ExternalServer& server = saved.server;

    renderAntenna(minecraft, answer != nullptr);
    drawLine(
        minecraft->font, 0, server.name, answer ? (int)Colors::White : (int)Colors::Dim,
        answer ? getStatus(*answer) : searching[ticks / 2 % 4]
    );
    const std::string address = server.address + ':' + std::to_string(server.port);
    drawLine(minecraft->font, 1, answer ? answer->name.C_String() + std::string("  ") + address : address, Colors::Dim);
}
