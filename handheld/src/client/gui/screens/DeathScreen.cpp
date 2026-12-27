#include "DeathScreen.h"
#include "../style/Colors.h"
#include "../../Minecraft.h"
#include "../../player/LocalPlayer.h"
#include "../../../locale/I18n.h"

// The buttons come later, so that a click of the fight does not press them
constexpr int WaitTicks = 30;

DeathScreen::DeathScreen() : respawn(I18n::get("deathScreen.respawn")), quit(I18n::get("deathScreen.quit")) {
    respawn.onClick = [this] {
        minecraft->player->respawn();
        minecraft->setScreen(nullptr);
    };
    quit.onClick = [this] { minecraft->leaveGame(); };
}

void DeathScreen::setupPositions() {
    const int gap = 20, buttonWidth = width * 2 / 5;
    respawn.width = quit.width = buttonWidth < 140 ? buttonWidth : 140;
    respawn.x = (width - gap) / 2 - respawn.width;
    quit.x = (width + gap) / 2;
    respawn.y = quit.y = height / 2;
}

void DeathScreen::tick() {
    Screen::tick();
    if (++ticks != WaitTicks) return;
    buttons = {&respawn, &quit};
    tabOrder = {&respawn, &quit};
    selectFirstControl();
}

void DeathScreen::render(int xm, int ym, float a) {
    fillGradient(0, 0, width, height, Colors::DeathTop, Colors::DeathBottom);
    glPushMatrix2();
    glScalef2(2, 2, 2);
    drawCenteredString(font, I18n::get("deathScreen.message"), width / 2 / 2, height / 8, Colors::White);
    glPopMatrix2();
    Screen::render(xm, ym, a);
}
