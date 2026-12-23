#include "AddServerScreen.h"
#include "../../components/TextBox.h"
#include "../../../Minecraft.h"
#include "../../../../network/ExternalServerFile.h"
#include "../../../../util/StringUtils.h"
#include <cstdlib>

AddServerScreen::AddServerScreen()
    : FormScreen("externalServerScreen.addServer"), action("playscreen.add", ButtonColor::Green) {
    action.onClick = [this] { add(); };
}

void AddServerScreen::init() {
    nameBox = &addTextBox("externalServerScreen.serverName", "", 16, "externalServerScreen.serverNameInput");
    addressBox = &addTextBox("externalServerScreen.serverAddress", "", 64, "externalServerScreen.serverAddressInput");
    portBox = &addTextBox("externalServerScreen.serverPort", "19132", 5, "externalServerScreen.serverPortInput");
    portBox->setValidChars("0123456789");
    setAction(action);
    addBackToKeys();
    tabIndex = 0;
    action.active = false;
}

void AddServerScreen::tick() {
    FormScreen::tick();
    action.active = ExternalServerFile::isValid(
        Util::stringTrim(nameBox->text), Util::stringTrim(addressBox->text), atoi(portBox->text.c_str())
    );
}

void AddServerScreen::add() {
    minecraft->externalServers.add(
        Util::stringTrim(nameBox->text), Util::stringTrim(addressBox->text), atoi(portBox->text.c_str())
    );
    close();
}

void AddServerScreen::close() {
    minecraft->screenChooser.setScreen(SCREEN_PLAY);
}
