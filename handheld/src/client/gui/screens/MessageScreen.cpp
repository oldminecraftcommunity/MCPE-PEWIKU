#include "MessageScreen.h"
#include "../Font.h"
#include "../style/GuiColors.h"
#include "../../Minecraft.h"
#include "../../../platform/input/Keyboard.h"
#include "../../../util/Mth.h"

static const int ColumnWidth = 260;
static const int ButtonGap = 8, TextGap = 6, AnswerGap = 16;

MessageScreen::MessageScreen(const std::string& title, const std::string& text)
:	title(title),
	text(text)
{
}

void MessageScreen::addAnswer(const std::string& label, ButtonColor color, std::function<void(Minecraft&)> action) {
	answers.emplace_back(new TextButton(label, color));
	TextButton* button = answers.back().get();
	button->onClick = [this, action] { action(*minecraft); };
	buttons.push_back(button);
	tabOrder.push_back(button);
	tabIndex = (int)tabOrder.size() - 1;
}

void MessageScreen::setupPositions() {
	const int column = Mth::Min(ColumnWidth, width - 20);
	titleLines = font->wrapWords(title, (float)column);
	textLines = font->wrapWords(text, (float)column);

	const int textHeight = (int)(titleLines.size() + textLines.size()) * font->lineHeight + TextGap;
	top = (height - textHeight - AnswerGap - TextButton::DefaultHeight) / 2;

	const int count = (int)answers.size();
	const int buttonWidth = Mth::Min(126, (column - ButtonGap * (count - 1)) / count);
	int x = (width - count * buttonWidth - ButtonGap * (count - 1)) / 2;
	for (auto& button : answers) {
		button->setArea(IntRectangle(x, top + textHeight + AnswerGap, buttonWidth, TextButton::DefaultHeight));
		x += buttonWidth + ButtonGap;
	}
}

void MessageScreen::render(int xm, int ym, float a) {
	renderMenuBackground();
	fill(0, 0, width, height, GuiColors::Dim);
	int y = top;
	for (const std::string& line : titleLines) {
		drawCenteredString(font, line, width / 2, y, GuiColors::Label);
		y += font->lineHeight;
	}
	y += TextGap;
	for (const std::string& line : textLines) {
		drawCenteredString(font, line, width / 2, y, GuiColors::Hint);
		y += font->lineHeight;
	}
	Screen::render(xm, ym, a);
}

void MessageScreen::keyPressed(int key) {
	if (key == Keyboard::KEY_ESCAPE) handleBackEvent(false);
	else Screen::keyPressed(key);
}

bool MessageScreen::handleBackEvent(bool isDown) {
	if (!isDown) answers.back()->onClick();
	return true;
}
