#include "DeleteScreens.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"

static void showPlayScreen(Minecraft& minecraft) {
    minecraft.screenChooser.setScreen(SCREEN_PLAY);
}

DeleteWorldScreen::DeleteWorldScreen(const LevelSummary& world)
    : MessageScreen(I18n::get("selectWorld.deleteQuestion"), I18n::format("selectWorld.deleteWarning", {world.name})) {
    const std::string id = world.id;
    addAnswer(I18n::get("createWorldScreen.delete"), ButtonColor::Red, [id](Minecraft& minecraft) {
        minecraft.getLevelSource()->deleteLevel(id);
        showPlayScreen(minecraft);
    });
    addAnswer(I18n::get("gui.cancel"), ButtonColor::Grey, showPlayScreen);
}

DeleteServerScreen::DeleteServerScreen(const ExternalServer& server)
    : MessageScreen(I18n::get("selectServer.deleteQuestion"), "'" + server.name + "'") {
    const int id = server.id;
    addAnswer(I18n::get("createWorldScreen.delete"), ButtonColor::Red, [id](Minecraft& minecraft) {
        minecraft.externalServers.remove(id);
        showPlayScreen(minecraft);
    });
    addAnswer(I18n::get("gui.cancel"), ButtonColor::Grey, showPlayScreen);
}
