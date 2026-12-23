#include "MouseHandler.h"
#include "player/input/ITurnInput.h"

extern void platform_setMouseGrabbed(bool grab);

MouseHandler::MouseHandler(ITurnInput* turnInput) : _turnInput(turnInput) {}

MouseHandler::MouseHandler() : _turnInput(nullptr) {}

MouseHandler::~MouseHandler() = default;

void MouseHandler::setTurnInput(ITurnInput* turnInput) {
    _turnInput = turnInput;
}

void MouseHandler::grab() {
    if (_grabbed) return;
    _grabbed = true;
    xd = 0;
    yd = 0;
    platform_setMouseGrabbed(true);
}

void MouseHandler::release() {
    if (!_grabbed) return;
    _grabbed = false;
    platform_setMouseGrabbed(false);
}

void MouseHandler::poll() {
    if (_turnInput != nullptr) {
        TurnDelta td = _turnInput->getTurnDelta();
        xd = td.x;
        yd = td.y;
    }
}