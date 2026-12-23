#include "AndroidInput.h"
#include "../input/Keyboard.h"
#include "../input/Mouse.h"

#include <game-activity/native_app_glue/android_native_app_glue.h>

#include <algorithm>

AndroidInput::AndroidInput() {
    fingers.fill(Free);
}

int AndroidInput::getKey(int androidKey) {
    if (androidKey >= AKEYCODE_A && androidKey <= AKEYCODE_Z) return Keyboard::KEY_A + androidKey - AKEYCODE_A;
    if (androidKey >= AKEYCODE_0 && androidKey <= AKEYCODE_9) return '0' + androidKey - AKEYCODE_0;
    switch (androidKey) {
    case AKEYCODE_BACK:
    case AKEYCODE_ESCAPE: return Keyboard::KEY_ESCAPE;
    case AKEYCODE_ENTER:
    case AKEYCODE_NUMPAD_ENTER:
    case AKEYCODE_DPAD_CENTER: return Keyboard::KEY_RETURN;
    case AKEYCODE_DEL: return Keyboard::KEY_BACKSPACE;
    case AKEYCODE_SPACE: return Keyboard::KEY_SPACE;
    case AKEYCODE_SHIFT_LEFT: return Keyboard::KEY_LSHIFT;
    case AKEYCODE_CTRL_LEFT: return Keyboard::KEY_LCTRL;
    case AKEYCODE_DPAD_LEFT: return 37;
    case AKEYCODE_DPAD_UP: return 38;
    case AKEYCODE_DPAD_RIGHT: return 39;
    case AKEYCODE_DPAD_DOWN: return 40;
    default: return 0;
    }
}

void AndroidInput::pressKey(int key) {
    Keyboard::feed(key, KeyboardAction::KEYDOWN);
    Keyboard::feed(key, KeyboardAction::KEYUP);
}

void AndroidInput::beginFrame() {
    for (int slot = 0; slot < Multitouch::MAX_POINTERS; ++slot)
        if (fingers[slot] == ReleaseLater && !Multitouch::isPressed(slot)) releaseFinger(slot);
}

void AndroidInput::feedMotion(const GameActivityMotionEvent& event, bool isInWorld) {
    const int action = event.action & AMOTION_EVENT_ACTION_MASK;
    if (action == AMOTION_EVENT_ACTION_CANCEL) {
        releaseAll();
        return;
    }
    const bool isDown = action == AMOTION_EVENT_ACTION_DOWN || action == AMOTION_EVENT_ACTION_POINTER_DOWN;
    const bool isUp = action == AMOTION_EVENT_ACTION_UP || action == AMOTION_EVENT_ACTION_POINTER_UP;
    if (!isDown && !isUp && action != AMOTION_EVENT_ACTION_MOVE) return;

    const unsigned changed =
        (event.action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
    const auto count = std::min<unsigned>(event.pointerCount, GAMEACTIVITY_MAX_NUM_POINTERS_IN_MOTION_EVENT);
    for (unsigned i = 0; i < count; ++i) {
        if ((isDown || isUp) && i != changed) continue;
        const GameActivityPointerAxes& pointer = event.pointers[i];
        // The index of a finger changes when another one lifts, its id does not
        auto finger = std::find(fingers.begin(), fingers.end(), pointer.id);
        if (isDown && finger == fingers.end()) finger = std::find(fingers.begin(), fingers.end(), Free);
        if (finger == fingers.end()) continue;

        const int slot = int(finger - fingers.begin());
        const short x = short(GameActivityPointerAxes_getX(&pointer));
        const short y = short(GameActivityPointerAxes_getY(&pointer));
        // The world reads the fingers once a tick: a tap shorter than a tick lasts until it is read
        if (isUp && isInWorld && Multitouch::isPressed(slot)) {
            *finger = ReleaseLater;
            feed(slot, MouseAction::ACTION_MOVE, MouseAction::DATA_DOWN, x, y);
            continue;
        }
        *finger = isUp ? Free : pointer.id;
        feed(
            slot, isDown || isUp ? MouseAction::ACTION_LEFT : MouseAction::ACTION_MOVE,
            isUp ? MouseAction::DATA_UP : MouseAction::DATA_DOWN, x, y
        );
    }
}

void AndroidInput::releaseAll() {
    for (int slot = 0; slot < Multitouch::MAX_POINTERS; ++slot)
        if (fingers[slot] != Free) releaseFinger(slot);
    for (int key = 0; key < 256; ++key)
        if (Keyboard::isKeyDown(key)) Keyboard::feed(key, KeyboardAction::KEYUP);
    Keyboard::reset();
    Mouse::reset();
    Multitouch::reset();
    Multitouch::resetThisUpdate();
}

void AndroidInput::releaseFinger(int slot) {
    feed(slot, MouseAction::ACTION_LEFT, MouseAction::DATA_UP, Multitouch::getX(slot), Multitouch::getY(slot));
    fingers[slot] = Free;
}

void AndroidInput::feed(int slot, char button, char state, short x, short y) {
    Multitouch::feed(button, state, x, y, slot);
    // The menus follow a single finger
    if (slot == 0) Mouse::feed(button, state, x, y);
}
