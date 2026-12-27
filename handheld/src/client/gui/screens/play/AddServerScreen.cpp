#include "AddServerScreen.h"
#include "PlayScreen.h"
#include "../../components/TextField.h"
#include "../../../Minecraft.h"
#include "../../../../network/ExternalServerFile.h"
#include "../../../../util/StringUtils.h"
#include <cstdlib>

AddServerScreen::AddServerScreen() : PageScreen("externalServerScreen.addServer", PageLayout::Form) {}

void AddServerScreen::init() {
    auto page = std::make_shared<Page>(*this, "externalServerScreen.addServer");
    nameField = new TextField("", 16);
    addressField = new TextField("", 64);
    portField = new TextField("19132", 5);
    portField->setValidChars("0123456789");
    page->addSpace(3);
    page->addField("externalServerScreen.serverName", nameField, "externalServerScreen.serverNameInput");
    page->addField("externalServerScreen.serverAddress", addressField, "externalServerScreen.serverAddressInput");
    page->addField("externalServerScreen.serverPort", portField, "externalServerScreen.serverPortInput");
    HeaderButton& action = page->setAction(new HeaderButton("playscreen.add", ButtonColor::Green));
    action.onClick = [this] { add(); };
    action.active = false;
    open(page);
}

void AddServerScreen::tick() {
    PageScreen::tick();
    getPage().action->active = ExternalServerFile::isValid(
        Util::stringTrim(nameField->text), Util::stringTrim(addressField->text), atoi(portField->text.c_str())
    );
}

void AddServerScreen::add() {
    minecraft->externalServers.add(
        Util::stringTrim(nameField->text), Util::stringTrim(addressField->text), atoi(portField->text.c_str())
    );
    close();
}

void AddServerScreen::close() {
    minecraft->setScreen(new PlayScreen(PlayScreen::Servers));
}
