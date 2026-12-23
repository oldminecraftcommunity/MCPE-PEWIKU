#include "MenuScreen.h"
#include "../components/ScrollList.h"
#include "../style/GuiColors.h"
#include "../../../platform/input/Keyboard.h"

MenuScreen::MenuScreen(const std::string& titleId) : header(titleId), back("gui.back") {
    header.left.push_back(&back);
    buttons.push_back(&back);
    back.onClick = [this] { close(); };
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
    fill(0, 0, width, height, GuiColors::Dim);
}

void MenuScreen::render(int xm, int ym, float a) {
    renderBackdrop();
    if (list) list->render(minecraft, xm, ym);
    header.render(minecraft, xm, ym);
    for (Button* button : buttons)
        button->render(minecraft, xm, ym);
}

void MenuScreen::keyPressed(int key) {
    if (key == Keyboard::KEY_ESCAPE)
        handleBackEvent(false);
    else
        Screen::keyPressed(key);
}

bool MenuScreen::handleBackEvent(bool isDown) {
    if (!isDown && !blurTextBox()) close();
    return true;
}
