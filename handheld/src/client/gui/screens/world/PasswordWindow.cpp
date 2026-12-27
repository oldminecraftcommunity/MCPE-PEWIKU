#include "PasswordWindow.h"
#include "../../Screen.h"
#include "../../components/TextField.h"
#include "../../components/buttons/TextButton.h"
#include "../../../../locale/I18n.h"
#include <memory>

constexpr int MaxPasswordLength = 32;

PasswordWindow::PasswordWindow(
    const std::string& title, const std::string& text, const std::string& hint, bool showsLetters
)
    : QuestionWindow(title, text) {
    TextField& field = addField(new TextField("", MaxPasswordLength));
    field.setSecret(showsLetters);
    field.name = title;
    field.hint = hint;
}

void PasswordWindow::addEnter(const std::string& text, const std::function<void(const std::string&)>& onEnter) {
    enter = &addButton(
        text,
        [this, onEnter] {
            const auto action = onEnter; // it can close this window
            action(getField()->text);
        },
        ButtonColor::Green
    );
    enter->active = false;
}

void PasswordWindow::tick(Minecraft* minecraft) {
    enter->active = !getField()->text.empty();
    QuestionWindow::tick(minecraft);
}

void askHostPassword(
    Screen& screen, WorldSettings& world, HostPassword password, const std::function<void()>& onSaved
) {
    const bool isServer = password == HostPassword::Server, isChange = world.hasPassword(password);
    const char* title = isServer ? "password.server" : "password.operators";
    const char* text = !isChange  ? "password.server.give"
                       : isServer ? "password.server.change"
                                  : "password.operators.change";
    auto window = std::make_unique<PasswordWindow>(
        I18n::get(title), I18n::get(text), I18n::get(isChange ? "password.hint.new" : "password.hint"), true
    );
    window->addButton(I18n::get("gui.cancel"), [&screen] { screen.closeQuestion(); });
    if (isChange)
        window->addButton(
            I18n::get("password.remove"),
            [&screen, &world, password] {
                world.setPassword(password, "");
                screen.closeQuestion();
            },
            ButtonColor::Red
        );
    window->addEnter(I18n::get("copyWorldScreen.save"), [&screen, &world, password, onSaved](const std::string& typed) {
        world.setPassword(password, typed);
        screen.closeQuestion();
        if (onSaved) onSaved();
    });
    screen.ask(std::move(window));
}
