#include "DisconnectionScreen.h"
#include "loading/DisconnectAdvice.h"
#include "loading/ServerJoin.h"
#include "../style/GuiColors.h"
#include "../../Minecraft.h"
#include "../../../locale/I18n.h"
#include "../../../network/RakNetInstance.h"

DisconnectionScreen::DisconnectionScreen(const std::string& reason) : MessageScreen(reason, ""), reason(reason) {}

void DisconnectionScreen::init() {
    const PingedCompatibleServer* server = minecraft->getJoinedServer();
    const DisconnectAdvice advice = DisconnectAdvice::find(reason);
    if (server) addText(ServerJoin::describe(*server), GuiColors::Text);
    if (*advice.hintKey) addText(I18n::get(advice.hintKey), GuiColors::Hint);

    if (server && advice.canRetry) {
        const PingedCompatibleServer joined = *server;
        addAnswer(I18n::get("disconnectionScreen.retry"), ButtonColor::Green, [joined](Minecraft& minecraft) {
            if (ServerJoin::leave(minecraft)) ServerJoin::start(minecraft, joined);
        });
    }
    addAnswer(I18n::get("disconnectionScreen.toServers"), ButtonColor::Grey, [](Minecraft& minecraft) {
        if (ServerJoin::leave(minecraft)) ServerJoin::showServers(minecraft);
    });
}

void DisconnectionScreen::tick() {
    // Nothing that comes later can replace the reason
    if (!isClosed) isClosed = ServerJoin::leave(*minecraft);
}
