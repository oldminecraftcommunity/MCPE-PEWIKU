#pragma once

#include "../../renderer/gles.h"
#include "../../renderer/states/EnableState.h"

// How the controls answer to the pointer. A chosen one is the one of several that is in use: it looks pressed.
enum class ControlState { Normal, Hovered, Pressed, Chosen, Disabled };

inline ControlState getControlState(bool active, bool pressed, bool hovered, bool chosen = false) {
    if (!active) return ControlState::Disabled;
    if (pressed) return ControlState::Pressed;
    if (chosen) return ControlState::Chosen;
    return hovered ? ControlState::Hovered : ControlState::Normal;
}

inline bool isDown(ControlState state) {
    return state == ControlState::Pressed || state == ControlState::Chosen;
}

// A tab or a category gives way under the pointer instead of going down
constexpr float PressedScale = 7 / 8.0f;

// The ARGB colour of a flat part of a control: lighter under the pointer, darker while pressed
inline int tintColor(int color, ControlState state) {
    const int percent = state == ControlState::Hovered ? 130 : state == ControlState::Pressed ? 80 : 100;
    auto tint = [&](int shift) {
        const int value = ((color >> shift) & 0xff) * percent / 100;
        return (value > 0xff ? 0xff : value) << shift;
    };
    return (color & 0xff000000) | tint(16) | tint(8) | tint(0);
}

// Draws a picture that takes the GL colour. A highlighted one is added to itself: it gets lighter and keeps its hue.
template <class Draw> void drawShaded(float shade, bool highlighted, const Draw& draw) {
    glColor4f2(shade, shade, shade, 1);
    draw();
    if (highlighted) {
        EnableState blend(GL_BLEND);
        glBlendFunc2(GL_SRC_ALPHA, GL_ONE);
        glColor4f2(1, 1, 1, 0.2f);
        draw();
        glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
    glColor4f2(1, 1, 1, 1);
}

// The same for a picture that looks alike in every state
template <class Draw> void drawInState(ControlState state, const Draw& draw) {
    const float shade = state == ControlState::Disabled ? 0.5f : state == ControlState::Pressed ? 0.8f : 1.0f;
    drawShaded(shade, state == ControlState::Hovered, draw);
}
