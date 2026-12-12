#include "LanguageScreen.h"
#include "LanguageScreenLayout.h"
#include "../../Minecraft.h"
#include "../Font.h"
#include "../../../locale/I18n.h"
#include "../../../platform/input/Keyboard.h"
#include "../../../platform/input/Mouse.h"
#include <map>
#include <memory>

LanguageScreen::LanguageScreen() : header(0, ""), back(0) {}

void LanguageScreen::init() {
	buttons = { &header, &back };

	// The original uses a std::map keyed by the native display text, so the
	// order stays the same when the user changes the interface language.
	std::map<std::string, std::string> sorted;
	for (const auto& language : I18n::getLanguages())
		sorted[language.get("%language.name (%language.region)")] = language.code;
	for (const auto& entry : sorted) {
		const int index = (int)rows.size();
		std::unique_ptr<Touch::TButton> row(new Touch::TButton(index, entry.first));
		row->outlined = true;
		row->toggled = entry.second == I18n::getCurrentLanguage().code;
		if (row->toggled) selectedIndex = index;
		codes.push_back(entry.second);
		rows.push_back(row.get());
		list.addChild(row.get());
		row.release();
	}
}

void LanguageScreen::refreshText() {
	back.setMsg(minecraft, "gui.back", width);
	header.msg = I18n::get("options.language");
}

void LanguageScreen::setupPositions() {
	refreshText();
	header.x = header.y = 0;
	header.width = width;
	int longestLabel = 0;
	for (auto* row : rows) {
		const int required = font->width(row->msg);
		if (required > longestLabel) longestLabel = required;
	}
	const auto area = LanguageScreenLayout::calculate(width, height, back.height, longestLabel);
	header.height = area.y;
	list.x = area.x;
	list.y = area.y;
	list.width = area.width;
	list.height = area.height;
	list.setupPositions();
	if (selectedIndex >= 0) list.scrollViewTo(*rows[selectedIndex]);
}

void LanguageScreen::tick() {
	list.tick(minecraft);
}

void LanguageScreen::render(int xm, int ym, float a) {
	renderMenuBackground();
	fill(0, 0, width, height, 0x7f000000);
	Screen::render(xm, ym, a);
	list.render(minecraft, xm, ym);
}

void LanguageScreen::choose(int index) {
	if (index < 0 || index >= (int)rows.size() || index == selectedIndex) return;
	if (!I18n::chooseLanguage(codes[index])) return;
	if (selectedIndex >= 0) rows[selectedIndex]->toggled = false;
	selectedIndex = index;
	rows[index]->toggled = true;
	minecraft->options.language = codes[index];
	minecraft->options.save();
	refreshText();
}

void LanguageScreen::mouseClicked(int x, int y, int button) {
	if (button == MouseAction::ACTION_LEFT) {
		pressY = y;
		pressed = list.childAt(x, y) != nullptr;
	}
	Screen::mouseClicked(x, y, button);
}

void LanguageScreen::mouseReleased(int x, int y, int button) {
	if (button == MouseAction::ACTION_LEFT) {
		if (pressed && LanguageScreenLayout::isTap(pressY, y)) {
			auto* row = static_cast<Touch::TButton*>(list.childAt(x, y));
			if (row) choose(row->id);
		}
		pressed = false;
	}
	Screen::mouseReleased(x, y, button);
}

void LanguageScreen::mouseScrolled(int x, int y, int delta) {
	if (list.pointInside(x, y) && !rows.empty())
		list.scrollBy(delta * rows.front()->height);
}

void LanguageScreen::keyPressed(int key) {
	const int count = (int)rows.size();
	if (key == Keyboard::KEY_ESCAPE || key == minecraft->options.keyMenuOk.key) {
		handleBackEvent(false);
	} else if (count && (key == minecraft->options.keyMenuNext.key ||
	                     key == minecraft->options.keyMenuPrevious.key)) {
		const bool next = key == minecraft->options.keyMenuNext.key;
		const int index = LanguageScreenLayout::adjacent(selectedIndex, count, next);
		choose(index);
		list.scrollViewTo(*rows[index]);
	} else {
		Screen::keyPressed(key);
	}
}

void LanguageScreen::buttonClicked(Button* button) {
	if (button == &back) handleBackEvent(false);
}

bool LanguageScreen::handleBackEvent(bool isDown) {
	if (!isDown) minecraft->screenChooser.setScreen(SCREEN_STARTMENU);
	return true;
}
