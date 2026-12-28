#include "MenuScreen.h"
#include "../components/ScrollList.h"
#include "../style/Colors.h"
#include "../../../platform/input/Keyboard.h"

MenuScreen::MenuScreen(const std::string& titleId)
    : header(titleId), back("gui.back", ButtonColor::Grey, HeaderButton::BackSpace) {
    header.left.push_back(&back);
    buttons.push_back(&back);
    back.onClick = [this] { goBack(); };
}

void MenuScreen::addHeaderButton(Button& button) {
    header.right.push_back(&button);
    buttons.push_back(&button);
}

void MenuScreen::setupPositions() {
    header.width = width;
    header.layout(*font);
}

void MenuScreen::renderBackdrop() {
    renderMenuBackground();
    fill(0, 0, width, height, Colors::MenuShade);
}

void MenuScreen::render(int xm, int ym, float a) {
    renderBackdrop();
    if (list) list->render(minecraft, xm, ym);
    header.render(minecraft, xm, ym);
    if (sideList) sideList->render(minecraft, xm, ym);
    for (GuiElement* button : buttons)
        button->render(minecraft, xm, ym);
}

void MenuScreen::keyPressed(int key) {
    if (key == Keyboard::KEY_ESCAPE)
        handleBackEvent(false);
    else
        Screen::keyPressed(key);
}

bool MenuScreen::handleBackEvent(bool isDown) {
    if (!isDown && !leaveInput()) goBack();
    return true;
}
