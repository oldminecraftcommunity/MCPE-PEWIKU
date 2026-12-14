#include "ConfirmScreen.h"
#include "../components/buttons/TextButton.h"
#include "../Font.h"
#include "../../Minecraft.h"
#include "../../../locale/I18n.h"

ConfirmScreen::ConfirmScreen(Screen* parent_, const std::string& title1_, const std::string& title2_, int id_)
:   parent(parent_),
	title1(title1_),
	title2(title2_),
	id(id_),
	yesButtonText(I18n::get("gui.ok")),
	noButtonText(I18n::get("gui.cancel")),
	yesButton(0),
	noButton(0)
{
}

ConfirmScreen::ConfirmScreen(Screen* parent_, const std::string& title1_, const std::string& title2_, const std::string& yesButton_, const std::string& noButton_, int id_ )
:   parent(parent_),
	title1(title1_),
	title2(title2_),
	id(id_),
	yesButtonText(yesButton_),
	noButtonText(noButton_)
{
}

ConfirmScreen::~ConfirmScreen() {
	delete yesButton;
	delete noButton;
}

void ConfirmScreen::init()
{
	yesButton = new TextButton(0, 0, 0, yesButtonText);
	noButton  = new TextButton(1, 0, 0, noButtonText);

	buttons.push_back(yesButton);
	buttons.push_back(noButton);

	tabButtons.push_back(yesButton);
	tabButtons.push_back(noButton);
}

void ConfirmScreen::setupPositions() {
	const int ButtonWidth = 120;
	const int ButtonHeight = 24;
	yesButton->x = width / 2 - ButtonWidth - 4;
	yesButton->y = height / 6 + 72;
	noButton->x = width / 2 + 4;
	noButton->y = height / 6 + 72;
	yesButton->width = noButton->width = ButtonWidth;
	yesButton->height = noButton->height = ButtonHeight;
}

bool ConfirmScreen::handleBackEvent(bool isDown) {
	if (!isDown)
		postResult(false);
	return true;
}

void ConfirmScreen::render( int xm, int ym, float a )
{
	renderBackground();

	drawCenteredString(font, title1, width / 2, 50, 0xffffff);
	int y = 70;
	for (const std::string& line : font->wrapWords(title2, width * 0.9f)) {
		drawCenteredString(font, line, width / 2, y, 0xffffff);
		y += font->lineHeight;
	}

	super::render(xm, ym, a);
}

void ConfirmScreen::buttonClicked( Button* button )
{
	postResult(button->id == 0);
}

void ConfirmScreen::postResult(bool isOk)
{
	parent->confirmResult(isOk, id);
}
