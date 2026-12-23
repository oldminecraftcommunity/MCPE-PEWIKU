#include "InBedScreen.h"
#include "../../Minecraft.h"
#include "../../player/LocalPlayer.h"
#include "../../../locale/I18n.h"
#include "../../../platform/input/Keyboard.h"

InBedScreen::InBedScreen() : wakeUp(I18n::get("multiplayer.stopSleeping")) {
    wakeUp.onClick = [this] { standUp(); };
    buttons = {&wakeUp};
    tabOrder = {&wakeUp};
}

void InBedScreen::setupPositions() {
    wakeUp.width = width / 2;
    wakeUp.x = (width - wakeUp.width) / 2;
    wakeUp.y = height - 2 * wakeUp.height;
}

void InBedScreen::render(int xm, int ym, float a) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    Screen::render(xm, ym, a);
    glDisable(GL_BLEND);
}

void InBedScreen::keyPressed(int key) {
    if (key == Keyboard::KEY_ESCAPE || key == Keyboard::KEY_E)
        standUp();
    else
        Screen::keyPressed(key);
}

void InBedScreen::standUp() {
    minecraft->player->stopSleepInBed(true, true, true);
}
