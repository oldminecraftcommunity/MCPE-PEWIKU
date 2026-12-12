#include "AddExternalServerScreen.h"
#include "../Font.h"
#include "../components/ImageButton.h"
#include "../../Minecraft.h"
#include "../../../locale/I18n.h"
#include "../../../platform/input/Keyboard.h"
#include "../../../util/StringUtils.h"
#include <algorithm>
#include <cstdlib>

AddExternalServerScreen::AddExternalServerScreen()
:	header(0, ""),
	back(1),
	addServer(2, ""),
	nameBox("", 16),
	addressBox("", 64),
	portBox("19132", 5)
{
	portBox.setValidChars("0123456789");
}

void AddExternalServerScreen::init() {
	header.msg = I18n::get("externalServerScreen.header");
	addServer.msg = I18n::get("externalServerScreen.addServer");
	nameBox.name = I18n::get("externalServerScreen.serverNameInput");
	addressBox.name = I18n::get("externalServerScreen.serverAddressInput");
	portBox.name = I18n::get("externalServerScreen.serverPortInput");
	panel.setBackground(minecraft, "gui/spritesheet.png", IntRectangle(34, 43, 14, 14), 3, 3);

	buttons = { &header, &back, &addServer };
	tabButtons = { &addServer, &back };
	textBoxes = { &nameBox, &addressBox, &portBox };
}

void AddExternalServerScreen::setupPositions() {
	back.setMsg(minecraft, "gui.back", width);
	header.width = width;
	header.height = back.height + 8;

	int y = back.height + 30;
	for (TextBox* box : textBoxes) {
		box->x = 10;
		box->y = y;
		box->width = width / 2 - 10;
		y += box->height + 18;
	}

	const std::string label = I18n::get("externalServerScreen.label");
	const int labelHeight = font->lineHeight * (int)font->wrapWords(label, width / 2 - 20.f).size();
	addServer.width = (std::max)(66, font->width(addServer.msg) + 10);
	addServer.x = (width - 10) / 4 * 3 - addServer.width / 2;
	addServer.y = back.height + 18 + labelHeight + 30;

	panel.x = 5;
	panel.y = header.height + 5;
	panel.width = width - 10;
	panel.height = height - header.height - 10;
}

void AddExternalServerScreen::render(int xm, int ym, float a) {
	const int white = 0xffffffff;
	renderMenuBackground();
	panel.render(minecraft, xm, ym);
	drawString(font, I18n::get("externalServerScreen.serverName"), 10, nameBox.y - 12, white);
	drawString(font, I18n::get("externalServerScreen.serverAddress"), 10, addressBox.y - 10, white);
	drawString(font, I18n::get("externalServerScreen.serverPort"), 10, portBox.y - 10, white);
	font->drawWordWrap(I18n::get("externalServerScreen.label"), width / 2 + 10.f, back.height + 18.f, width / 2 - 20.f, white);
	for (TextBox* box : textBoxes)
		box->render(minecraft, xm, ym);
	Screen::render(xm, ym, a);
}

void AddExternalServerScreen::buttonClicked(Button* button) {
	if (button == &back) handleBackEvent(false);
	else if (button == &addServer) add();
}

void AddExternalServerScreen::add() {
	const std::string name = Util::stringTrim(nameBox.text);
	const std::string address = Util::stringTrim(addressBox.text);
	const int port = atoi(portBox.text.c_str());
	const bool isValid = !name.empty() && !address.empty() && address.find(':') == std::string::npos
		&& port > 0 && port <= 65535;
	if (!isValid) return;
	minecraft->externalServers.add(name, address, port);
	minecraft->screenChooser.setScreen(SCREEN_PLAY);
}

void AddExternalServerScreen::keyPressed(int key) {
	if (key == Keyboard::KEY_ESCAPE) handleBackEvent(false);
	else Screen::keyPressed(key);
}

bool AddExternalServerScreen::handleBackEvent(bool isDown) {
	if (!isDown && !blurTextBox())
		minecraft->screenChooser.setScreen(SCREEN_PLAY);
	return true;
}
