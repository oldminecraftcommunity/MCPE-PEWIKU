#include "MessageScreen.h"
#include "MessageScreenLayout.h"
#include "../style/Colors.h"
#include "../../Minecraft.h"
#include "../../../platform/input/Keyboard.h"

MessageScreen::MessageScreen(const std::string& title, const std::string& text) {
    message.add(title, Colors::White);
    message.add(text, Colors::Hint);
}

void MessageScreen::addText(const std::string& text, int color) {
    message.add(text, color);
}

TextButton&
MessageScreen::addAnswer(const std::string& label, ButtonColor color, std::function<void(Minecraft&)> action) {
    answers.emplace_back(new TextButton(label, color));
    TextButton* button = answers.back().get();
    button->onClick = [this, action] { action(*minecraft); };
    buttons.push_back(button);
    tabOrder.push_back(button);
    tabIndex = (int)tabOrder.size() - 1;
    return *button;
}

void MessageScreen::setupPositions() {
    using namespace MessageScreenLayout;
    message.width = column(width);
    message.wrap(*font);

    const int bodyHeight = body ? body->height : 0;
    const Layout layout =
        calculate(width, height, message.height, bodyHeight, (int)answers.size(), TextButton::DefaultHeight);
    message.x = layout.text.x;
    message.y = layout.text.y;
    if (body) {
        body->setArea(layout.body);
        body->setupPositions();
    }
    for (std::size_t i = 0; i < answers.size(); ++i)
        answers[i]->setArea(layout.answer((int)i));
}

void MessageScreen::renderBackdrop() {
    renderMenuBackground();
    fill(0, 0, width, height, Colors::MenuShade);
}

void MessageScreen::render(int xm, int ym, float a) {
    renderBackdrop();
    message.render(minecraft, xm, ym);
    if (body) body->render(minecraft, xm, ym);
    Screen::render(xm, ym, a);
}

void MessageScreen::keyPressed(int key) {
    if (key == Keyboard::KEY_ESCAPE)
        handleBackEvent(false);
    else
        Screen::keyPressed(key);
}

bool MessageScreen::handleBackEvent(bool isDown) {
    if (!isDown && !answers.empty() && answers.back()->active) answers.back()->onClick();
    return true;
}
