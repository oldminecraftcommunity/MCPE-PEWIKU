#pragma once

#include "../Screen.h"
#include "../components/PackedScrollContainer.h"
#include "../components/touch/HeaderButton.h"
#include "../components/touch/THeader.h"

class LanguageScreen : public Screen {
public:
	LanguageScreen();
	void init() override;
	void setupPositions() override;
	void tick() override;
	void render(int xm, int ym, float a) override;
	bool handleBackEvent(bool isDown) override;
	bool isInGameScreen() override { return false; }
	bool renderGameBehind() override { return true; }

protected:
	void buttonClicked(Button* button) override;
	void mouseClicked(int x, int y, int button) override;
	void mouseReleased(int x, int y, int button) override;
	void mouseScrolled(int x, int y, int delta) override;
	void keyPressed(int key) override;

private:
	void refreshText();
	void choose(int index);

	Touch::THeader header;
	Touch::HeaderButton back;
	PackedScrollContainer list;
	std::vector<Touch::TButton*> rows; // owned by list
	std::vector<std::string> codes;
	int selectedIndex = -1;
	int pressY = 0;
	bool pressed = false;
};
