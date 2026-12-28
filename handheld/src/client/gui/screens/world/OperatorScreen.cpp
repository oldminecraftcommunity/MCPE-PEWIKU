#include "OperatorScreen.h"
#include "PasswordWindow.h"
#include "../../../Minecraft.h"
#include "../../../../network/password/PasswordPrompt.h"
#include "../../../../world/settings/WorldSettings.h"

constexpr int AnswerTicks = 40; // the host has two seconds to say that the password is wrong

void OperatorScreen::init() {
    ask();
}

void OperatorScreen::ask() {
    waitedTicks = 0;
    answerHost(*this, *minecraft, true, [this] { minecraft->setScreen(nullptr); });
}

void OperatorScreen::tick() {
    Screen::tick();
    const PasswordPrompt* prompt = minecraft->getPasswordPrompt();
    const WorldSettings* world = minecraft->getWorldSettings();
    if (prompt && prompt->isCounting()) return;
    if (prompt && prompt->isOpen()) {
        if (!isAsking()) ask();
    } else if (isAsking() || (world && world->canEdit()) || ++waitedTicks > AnswerTicks) {
        minecraft->setScreen(nullptr);
    }
}
