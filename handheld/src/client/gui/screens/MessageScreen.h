#pragma once

#include "../Screen.h"
#include "../components/buttons/TextButton.h"
#include <functional>
#include <memory>
#include <string>

// A message with a row of answers under it, on the darkened panorama
class MessageScreen : public Screen {
public:
	MessageScreen(const std::string& title, const std::string& text);

	// The keys choose the last answer first, and Escape gives it
	void addAnswer(const std::string& label, ButtonColor color, std::function<void(Minecraft&)> action);

	void setupPositions() override;
	void render(int xm, int ym, float a) override;
	bool handleBackEvent(bool isDown) override;
	bool isInGameScreen() override { return false; }

protected:
	void keyPressed(int key) override;

private:
	const std::string title, text;
	std::vector<std::string> titleLines, textLines;
	std::vector<std::unique_ptr<TextButton>> answers;
	int top = 0;
};
