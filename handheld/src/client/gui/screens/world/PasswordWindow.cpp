#include "PasswordWindow.h"
#include "../../Screen.h"
#include "../../components/TextField.h"
#include "../../components/buttons/TextButton.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"
#include "../../../../network/password/PasswordPrompt.h"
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

void PasswordWindow::setText(const std::string& typed) {
    getField()->text = typed;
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

void answerHost(Screen& screen, Minecraft& minecraft, bool isShaded, const std::function<void()>& onCancel) {
    const PasswordPrompt& prompt = *minecraft.getPasswordPrompt();
    const PasswordQuestion& question = prompt.getQuestion();
    const std::string nick = minecraft.options.username;
    const bool isOperator = question.lock == PasswordLock::Operator;

    std::string title, text;
    if (isOperator) {
        title = I18n::get("password.operator");
        text = I18n::get("password.operator.about");
    } else if (question.lock == PasswordLock::Server) {
        title = I18n::get("password.server");
        text = I18n::get("password.server.about");
    } else if (question.isNew) {
        title = I18n::get("password.nick.new");
        text = I18n::format("password.nick.new.about", {nick});
    } else {
        title = I18n::format("password.nick", {nick});
        text = I18n::get("password.nick.about");
    }

    // A password that the player makes up is seen, a known one is hidden
    auto window = std::make_unique<PasswordWindow>(title, text, I18n::get("password.hint"), question.isNew);
    window->setShade(isShaded);
    if (question.isRepeated) {
        window->setError(I18n::get("password.wrong"));
        window->setText(prompt.getWrongPassword());
    }
    window->addButton(I18n::get(isOperator ? "password.notNow" : "password.leave"), [&screen, &minecraft, onCancel] {
        if (PasswordPrompt* asked = minecraft.getPasswordPrompt()) asked->cancel();
        screen.closeQuestion();
        onCancel();
    });
    window->addEnter(
        I18n::get(isOperator ? "gui.done" : "password.enter"), [&screen, &minecraft](const std::string& typed) {
            if (PasswordPrompt* asked = minecraft.getPasswordPrompt()) asked->enter(typed);
            screen.closeQuestion();
        }
    );
    screen.ask(std::move(window));
}
