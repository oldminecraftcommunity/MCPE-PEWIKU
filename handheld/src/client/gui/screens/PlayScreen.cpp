#include "PlayScreen.h"
#include "CreateWorldScreen.h"
#include "../components/LocalWorldItem.h"
#include "../components/ServerItem.h"
#include "../../Minecraft.h"
#include "../../sound/SoundEngine.h"
#include "../../../locale/I18n.h"
#include "../../../platform/input/Keyboard.h"
#include "../../../platform/input/Mouse.h"
#include <algorithm>
#include <cstdlib>

PlayScreen::PlayScreen()
:	header(0, ""),
	back(1),
	create(2, true)
{
}

void PlayScreen::init() {
	header.msg = I18n::get("playscreen.header.local");
	buttons = { &header, &back, &create };
	panel.setBackground(minecraft, "gui/spritesheet.png", IntRectangle(34, 43, 14, 14), 3, 3);

	LevelSummaryList levels;
	minecraft->getLevelSource()->getLevelList(levels);
	for (const LevelSummary& level : levels)
		if (level.id != LevelStorageSource::TempLevelId)
			worlds.push_back(level);
	std::sort(worlds.begin(), worlds.end());

	minecraft->raknetInstance->clearServerList();
	minecraft->locateMultiplayer();
	servers.reset(new ServerBrowser(*minecraft->raknetInstance, minecraft->externalServers.getServers()));
	buildList();
}

void PlayScreen::removed() {
	// Joining a server has already ended the search
	if (minecraft->isLookingForMultiplayer)
		minecraft->cancelLocateMultiplayer();
}

void PlayScreen::buildList() {
	releaseRowButton();
	list.clearAll();
	rows.clear();
	lanRows.clear();
	tabButtons.clear();

	for (const ServerBrowser::SavedServer& saved : servers->getSavedServers())
		addRow(new SavedServerItem(minecraft, *servers, saved));
	for (const PingedCompatibleServer& server : servers->getLanServers()) {
		lanRows.push_back(new LanServerItem(server));
		addRow(lanRows.back());
	}
	for (const LevelSummary& world : worlds)
		addRow(new LocalWorldItem(minecraft, world));

	tabButtons.push_back(&create);
	tabButtons.push_back(&back);
	if (tabButtonIndex >= (int)tabButtons.size()) tabButtonIndex = 0;
	list.setupPositions();
}

void PlayScreen::addRow(PlayListItem* row) {
	list.addChild(row);
	rows.push_back(row);
	tabButtons.insert(tabButtons.end(), row->getButtons().begin(), row->getButtons().end());
}

void PlayScreen::setupPositions() {
	back.setMsg(minecraft, "gui.back", width);
	create.setMsg(minecraft, "playscreen.new", width);
	header.width = width;
	header.height = back.height + 8;

	list.x = 10;
	list.y = header.height + 6;
	list.width = width - 20;
	list.height = height - list.y - 6;
	list.setupPositions();

	panel.x = list.x - 3;
	panel.y = list.y - 3;
	panel.width = list.width + 6;
	panel.height = list.height + 6;
}

void PlayScreen::tick() {
	servers->tick();
	if (!pressedRowButton) updateLanServers();
	list.tick(minecraft);
}

void PlayScreen::updateLanServers() {
	const ServerList found = servers->getLanServers();
	bool isSame = found.size() == lanRows.size();
	for (size_t i = 0; isSame && i < found.size(); ++i)
		isSame = found[i].address == lanRows[i]->server.address;
	if (!isSame) {
		const bool isFocusShown = tabButtons[tabButtonIndex]->selected;
		buildList();
		if (isFocusShown) updateTabButtonSelection();
		return;
	}
	for (size_t i = 0; i < found.size(); ++i)
		lanRows[i]->server = found[i];
}

void PlayScreen::render(int xm, int ym, float a) {
	// A drag scrolls the list instead of pressing a row
	const int dragDistance = 20;
	if (pressedRowButton && (std::abs(xm - pressX) > dragDistance || std::abs(ym - pressY) > dragDistance))
		releaseRowButton();

	renderMenuBackground();
	panel.render(minecraft, xm, ym);
	Screen::render(xm, ym, a);
	list.render(minecraft, xm, ym);
}

Button* PlayScreen::rowButtonAt(int x, int y) {
	auto* row = static_cast<PlayListItem*>(list.childAt(x, y));
	if (row)
		for (Button* button : row->getButtons())
			if (button->pointInside(x, y)) return button;
	return nullptr;
}

void PlayScreen::releaseRowButton() {
	if (pressedRowButton) pressedRowButton->released(-1, -1);
	pressedRowButton = nullptr;
}

void PlayScreen::mouseClicked(int x, int y, int button) {
	if (button == MouseAction::ACTION_LEFT) {
		releaseRowButton();
		pressedRowButton = rowButtonAt(x, y);
		if (pressedRowButton) pressedRowButton->setPressed();
		pressX = x;
		pressY = y;
	}
	Screen::mouseClicked(x, y, button);
}

void PlayScreen::mouseReleased(int x, int y, int button) {
	if (button == MouseAction::ACTION_LEFT && pressedRowButton) {
		Button* pressed = pressedRowButton;
		releaseRowButton();
		if (pressed == rowButtonAt(x, y)) {
			minecraft->soundEngine->playUI("random.click", 1, 1);
			buttonClicked(pressed);
			return;
		}
	}
	Screen::mouseReleased(x, y, button);
}

void PlayScreen::mouseMoved(int x, int y) {
	const Button* hovered = rowButtonAt(x, y);
	for (PlayListItem* row : rows)
		for (Button* button : row->getButtons())
			button->selected = button == hovered;
}

void PlayScreen::mouseScrolled(int x, int y, int delta) {
	if (!list.pointInside(x, y)) return;
	releaseRowButton();
	list.scrollBy(delta * 32);
}

void PlayScreen::keyPressed(int key) {
	if (key == Keyboard::KEY_ESCAPE) {
		handleBackEvent(false);
		return;
	}
	Screen::keyPressed(key);
	// The button can have deleted this screen
	if (key == minecraft->options.keyMenuOk.key) return;
	for (PlayListItem* row : rows)
		for (Button* button : row->getButtons())
			if (button == tabButtons[tabButtonIndex]) list.scrollViewTo(*row);
}

void PlayScreen::buttonClicked(Button* button) {
	if (button == &back) {
		handleBackEvent(false);
		return;
	}
	if (button == &create) {
		minecraft->setScreen(new CreateWorldScreen());
		return;
	}
	for (PlayListItem* row : rows) {
		const std::vector<Button*>& rowButtons = row->getButtons();
		if (std::find(rowButtons.begin(), rowButtons.end(), button) != rowButtons.end()) {
			// The call can delete this screen
			row->buttonClicked(minecraft, button);
			return;
		}
	}
}

bool PlayScreen::handleBackEvent(bool isDown) {
	if (!isDown) minecraft->screenChooser.setScreen(SCREEN_STARTMENU);
	return true;
}
