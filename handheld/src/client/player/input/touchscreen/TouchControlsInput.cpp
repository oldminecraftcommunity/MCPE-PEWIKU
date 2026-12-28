#include "TouchControlsInput.h"

#include <algorithm>
#include <optional>
#include <span>
#include <vector>

#include "../../../../AppPlatform.h"
#include "../../../../platform/input/Multitouch.h"
#include "../../../../platform/time.h"
#include "../../../../world/entity/player/Player.h"
#include "../../../Minecraft.h"
#include "../../../gui/Gui.h"
#include "../../../sound/SoundEngine.h"

namespace {

constexpr float SneakingSpeed = 0.3f;

} // namespace

TouchControlsInput::TouchControlsInput(Minecraft* minecraft, Options* options)
    : minecraft(minecraft), options(options), keyboard(options), controls(makeLayout(*minecraft)) {}

TouchControlsLayout TouchControlsInput::makeLayout(Minecraft& minecraft) {
    const Options& options = minecraft.options;
    const GuiScale::Window window = {
        minecraft.width, minecraft.height, minecraft.platform()->getPixelsPerMillimeter(), true
    };
    TouchControlsLayout::Style style;
    style.walk = static_cast<WalkControl>(options.walkControl);
    style.size = options.touchButtonSize;
    style.isLeftHanded = options.isLeftHanded;
    style.isJumpSwapped = options.isJumpSwapped;
    return {window.width, window.height, Gui::scale, GuiScale::suggest(window).getStep(), style};
}

void TouchControlsInput::onConfigChanged(const Config&) {
    controls.setLayout(makeLayout(*minecraft));
}

void TouchControlsInput::releaseAllKeys() {
    keyboard.releaseAllKeys();
    controls.release();
    stick.reset();
    xa = ya = 0;
    jumping = wantUp = wantDown = false;
}

void TouchControlsInput::tick(Player* player) {
    const int* ids;
    const int count = Multitouch::getActivePointerIdsThisUpdate(&ids);
    std::vector<TouchControls::Finger> fingers;
    for (const int id : std::span(ids, count))
        fingers.push_back(
            {id, Multitouch::getX(id), Multitouch::getY(id), Multitouch::isPressed(id), Multitouch::isPointerDown(id)}
        );
    controls.update(fingers, player->abilities.flying, player->isInWater());
    keyboard.tick(player);

    jumping = controls.isJumping() || keyboard.jumping;
    sneaking = controls.isSneaking() || keyboard.sneaking;
    // The keyboard is already slower while its own key is down
    const float speed = sneaking ? SneakingSpeed : 1, keySpeed = keyboard.sneaking ? 1 : speed;
    xa = std::clamp(speed * controls.getLeft() + keySpeed * keyboard.xa, -1.f, 1.f);
    ya = std::clamp(speed * controls.getForward() + keySpeed * keyboard.ya, -1.f, 1.f);
    wantUp = controls.isRising() || keyboard.wantUp;
    wantDown = controls.isFalling() || keyboard.wantDown;

    if (controls.isClicked(TouchButton::StopFlying)) player->abilities.flying = false;
    if (!options->hideGui) openScreens();
}

void TouchControlsInput::render(float) {
    if (options->hideGui) return;
    moveStick();
    keys.render(minecraft, controls, stick, minecraft->gui.chat.hasUnread());
}

void TouchControlsInput::moveStick() {
    const TouchControlsLayout& layout = controls.getLayout();
    const std::optional<int> finger = controls.getStickFinger();
    // The controls learn about a lifted finger with the next tick
    if (finger && Multitouch::isPointerDown(*finger))
        stick.pull(layout.getPull(Multitouch::getX(*finger), Multitouch::getY(*finger)), layout.getFarthestPull());
    else
        stick.letGo();

    const double now = getTimeS();
    stick.update(static_cast<float>(now - stickTime));
    stickTime = now;
}

// Resets the pointers
void TouchControlsInput::openScreens() {
    const bool isPause = controls.isClicked(TouchButton::Pause);
    if (!isPause && !controls.isClicked(TouchButton::Chat)) return;
    minecraft->soundEngine->playUI("random.click", 1, 1);
    if (isPause)
        minecraft->pauseGame(false);
    else
        minecraft->screenChooser.setScreen(SCREEN_CHAT);
}
