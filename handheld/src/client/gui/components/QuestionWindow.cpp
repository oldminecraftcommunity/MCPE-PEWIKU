#include "QuestionWindow.h"
#include "ChoiceLayout.h"
#include "QuestionWindowLayout.h"
#include "TextField.h"
#include "buttons/TextButton.h"
#include "../Font.h"
#include "../Screen.h"
#include "../style/Frames.h"
#include "../style/Colors.h"
#include "../../Minecraft.h"
#include "../../../locale/I18n.h"
#include "../../../platform/input/Keyboard.h"

QuestionWindow::QuestionWindow(const std::string& title, const std::string& text) : title(title), text(text) {}

TextButton&
QuestionWindow::addButton(const std::string& text, const std::function<void()>& onClick, ButtonColor color) {
    TextButton& button = addChild(new TextButton(text, color));
    button.onClick = onClick;
    buttons.push_back(&button);
    return button;
}

TextField& QuestionWindow::addField(TextField* newField) {
    field = &addChild(newField);
    return *field;
}

void QuestionWindow::layout(Font& font, int screenWidth, int screenHeight, int visibleHeight) {
    using namespace QuestionWindowLayout;
    screen = IntRectangle(0, 0, screenWidth, screenHeight);
    const std::string& shown = error.empty() ? text : error;

    // Without a field the window is a little narrower while its texts fit
    int windowWidth = widest(screenWidth, Width);
    const int textWidth = windowWidth - 2 * Padding;
    if (field || font.width(title) > textWidth || font.width(shown) > 2 * textWidth)
        windowWidth = widest(screenWidth, WidthWithField);
    lines = font.wrapWords(shown, (float)(windowWidth - 2 * Padding));

    const Content content = {(int)lines.size(), field != nullptr, !error.empty()};
    const auto layout = calculate(screenWidth, visibleHeight, windowWidth, content);
    setArea(layout.window);
    hasTitle = layout.hasTitle;
    hasLines = layout.hasLines;
    titleY = layout.titleY;
    linesY = layout.linesY;
    if (field) {
        field->setArea(layout.field);
        field->setupPositions();
    }

    std::vector<int> widths;
    for (const TextButton* button : buttons)
        widths.push_back(font.width(button->msg));
    const IntRectangle& row = layout.buttons;
    const auto parts = ChoiceLayout::split(row.x, row.w, widths, ButtonGap);
    for (size_t i = 0; i < buttons.size(); ++i)
        buttons[i]->setArea(IntRectangle(parts[i].x, row.y, parts[i].width, row.h));
}

void QuestionWindow::render(Minecraft* minecraft, int xm, int ym) {
    if (isShaded) fill(screen, Colors::QuestionShade);
    glColor4f2(1, 1, 1, 1);
    Frames::draw(minecraft, NewFrames::Panel, getArea());

    Font* font = minecraft->font;
    const int middle = x + width / 2;
    if (hasTitle) drawCenteredString(font, title, middle, titleY, Colors::White);
    const int color = error.empty() ? Colors::Soft : Colors::Wrong;
    for (int i = 0; hasLines && i < (int)lines.size(); ++i)
        drawCenteredString(font, lines[i], middle, linesY + QuestionWindowLayout::LineStep * i, color);
    GuiElementContainer::render(minecraft, xm, ym);
}

bool QuestionWindow::keyPressed(Minecraft* minecraft, int key) {
    if (key != Keyboard::KEY_ESCAPE && key != Keyboard::KEY_RETURN) return false;
    TextButton& button = key == Keyboard::KEY_ESCAPE ? *buttons.front() : *buttons.back();
    const bool isSafe = key == Keyboard::KEY_ESCAPE || button.color != ButtonColor::Red;
    if (button.active && isSafe) button.click(minecraft);
    return true;
}

void askQuestion(
    Screen& screen, const std::string& title, const std::string& text, const std::string& answer, ButtonColor color,
    const std::function<void()>& act
) {
    auto window = std::make_unique<QuestionWindow>(title, text);
    window->addButton(I18n::get("gui.cancel"), [&screen] { screen.closeQuestion(); });
    window->addButton(
        answer,
        [&screen, act] {
            const std::function<void()> action = act; // it can open another screen, and this one is gone then
            screen.closeQuestion();
            action();
        },
        color
    );
    screen.ask(std::move(window));
}
