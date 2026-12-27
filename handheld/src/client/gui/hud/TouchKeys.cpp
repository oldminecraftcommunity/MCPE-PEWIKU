#include "TouchKeys.h"
#include "../Gui.h"
#include "../style/Colors.h"
#include "../style/Frames.h"
#include "../style/Icons.h"
#include "../../Minecraft.h"
#include "../../renderer/Tesselator.h"
#include "../../renderer/Textures.h"
#include "../../renderer/gles.h"
#include <array>
#include <cmath>
#include <numbers>

namespace {

using Look = TouchControls::Look;

constexpr TouchButton Keys[] = {
    TouchButton::Up,     TouchButton::Left,    TouchButton::Right,      TouchButton::Down,
    TouchButton::UpLeft, TouchButton::UpRight, TouchButton::Jump,       TouchButton::Sneak,
    TouchButton::Rise,   TouchButton::Fall,    TouchButton::StopFlying,
};

// The six ways and then the other keys, each time with the pressed ones in the row below
IntRectangle getPicture(TouchButton button, Look look) {
    constexpr int Size = TouchControlsLayout::ButtonSize, Ways = 6;
    if (look == Look::On) return {0, 4 * Size, Size, Size};
    const int index = static_cast<int>(button);
    const int row = (index < Ways ? 0 : 2) + (look == Look::Down ? 1 : 0);
    return {index % Ways * Size, row * Size, Size, Size};
}

IntRectangle toGui(const IntRectangle& place) {
    const int scale = Gui::scale.value;
    return {place.x / scale, place.y / scale, place.w / scale, place.h / scale};
}

} // namespace

void TouchKeys::render(Minecraft* minecraft, const TouchControls& controls, bool hasUnreadMessages) {
    const TouchControlsLayout& layout = controls.getLayout();
    if (layout.getStyle().walk == WalkControl::Stick) drawStick(controls);

    glEnable2(GL_BLEND);
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable2(GL_ALPHA_TEST); // the faint keys are below its limit
    for (const TouchButton button : Keys) {
        const Look look = controls.getLook(button);
        const IntRectangle& place = layout.get(button);
        if (look != Look::Hidden && place.w > 0) drawKey(minecraft, place, button, look);
    }
    glEnable2(GL_ALPHA_TEST);
    // These two have the scale of the interface
    const IntRectangle chat = toGui(layout.get(TouchButton::Chat));
    drawCornerButton(minecraft, chat, NewIcons::Chat, controls.getLook(TouchButton::Chat));
    if (hasUnreadMessages) drawUnreadMark(chat);
    const IntRectangle pause = toGui(layout.get(TouchButton::Pause));
    drawCornerButton(minecraft, pause, NewIcons::Pause, controls.getLook(TouchButton::Pause));
    glDisable2(GL_BLEND);
}

void TouchKeys::drawKey(Minecraft* minecraft, const IntRectangle& place, TouchButton button, Look look) {
    constexpr float FaintOpacity = 0.3f;
    const Sheet& sheet = NewSheets::Touch;
    const IntRectangle picture = getPicture(button, look);
    const float left = Gui::scale.toGui((float)place.x), right = Gui::scale.toGui((float)place.right());
    const float top = Gui::scale.toGui((float)place.y), bottom = Gui::scale.toGui((float)place.bottom());
    const float u0 = picture.x / (float)sheet.width, u1 = picture.right() / (float)sheet.width;
    const float v0 = picture.y / (float)sheet.height, v1 = picture.bottom() / (float)sheet.height;

    minecraft->textures->loadAndBindTexture(sheet.name);
    glColor4f2(1, 1, 1, look == Look::Faint ? FaintOpacity : 1);
    Tesselator& t = Tesselator::instance;
    t.begin();
    t.vertexUV(left, bottom, 0, u0, v1);
    t.vertexUV(right, bottom, 0, u1, v1);
    t.vertexUV(right, top, 0, u1, v0);
    t.vertexUV(left, top, 0, u0, v0);
    t.draw();
    glColor4f2(1, 1, 1, 1);
}

void TouchKeys::drawCornerButton(
    Minecraft* minecraft, const IntRectangle& place, const Icon& icon, TouchControls::Look look
) {
    constexpr float PlateOpacity = 0.65f;
    const bool isPressed = look == Look::Down;
    glColor4f2(1, 1, 1, PlateOpacity);
    Frames::draw(minecraft, isPressed ? NewFrames::ButtonDown : NewFrames::Button, place);
    Icons::draw(minecraft, icon, place, isPressed ? ControlState::Pressed : ControlState::Normal);
}

void TouchKeys::drawUnreadMark(const IntRectangle& chat) {
    const int x = chat.x + 11, y = chat.y + 4;
    fill(x, y, x + 5, y + 5, ControlColors::UnreadEdge);
    fill(x + 1, y + 1, x + 4, y + 4, ControlColors::Unread);
    glEnable2(GL_BLEND);
}

void TouchKeys::drawStick(const TouchControls& controls) {
    // The plate has two shades that follow the knob, the farther the smaller they are
    constexpr float KnobMiddleShare = 0.6f;
    const IntRectangle& area = controls.getLayout().getWalkArea();
    const IntRectangle knob = controls.getKnob();
    const float x = area.x + area.w / 2.0f, y = area.y + area.h / 2.0f, radius = area.w / 2.0f;
    const float knobX = knob.x + knob.w / 2.0f, knobY = knob.y + knob.h / 2.0f, knobRadius = knob.w / 2.0f;

    drawDisc(x, y, radius, TouchColors::Plate);
    for (const float share : {0.8f, 0.6f}) {
        const float follow = (1 - share) * area.w / (area.w - knob.w);
        drawDisc(x + (knobX - x) * follow, y + (knobY - y) * follow, radius * share, TouchColors::Shade);
    }
    drawDisc(knobX, knobY, knobRadius, TouchColors::Knob, knobRadius * KnobMiddleShare);
    drawDisc(knobX, knobY, knobRadius * KnobMiddleShare, TouchColors::KnobMiddle);
}

void TouchKeys::drawDisc(float x, float y, float radius, int color, float hole) {
    constexpr int Segments = 64;
    // The edge is a window pixel wide and goes to nothing
    struct Ring {
        float inner, outer;
        float innerAlpha, outerAlpha;
    };
    const std::array rings = {Ring{hole, radius - 0.5f, 1, 1}, Ring{radius - 0.5f, radius + 0.5f, 1, 0}};
    const float opacity = (color >> 24 & 0xff) / 255.0f;
    const auto part = [color](int shift) { return (color >> shift & 0xff) / 255.0f; };

    glEnable2(GL_BLEND);
    glDisable2(GL_TEXTURE_2D);
    glDisable2(GL_ALPHA_TEST);
    glBlendFunc2(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glShadeModel2(GL_SMOOTH);
    Tesselator& t = Tesselator::instance;
    t.begin();
    const auto add = [&](float angle, float distance, float alpha) {
        t.color(part(16), part(8), part(0), opacity * alpha);
        t.vertex(Gui::scale.toGui(x + std::cos(angle) * distance), Gui::scale.toGui(y + std::sin(angle) * distance), 0);
    };
    for (const Ring& ring : rings) {
        for (int i = 0; i < Segments; ++i) {
            const float from = 2 * std::numbers::pi_v<float> * i / Segments;
            const float to = 2 * std::numbers::pi_v<float> * (i + 1) / Segments;
            add(from, ring.inner, ring.innerAlpha);
            add(to, ring.inner, ring.innerAlpha);
            add(to, ring.outer, ring.outerAlpha);
            add(from, ring.outer, ring.outerAlpha);
        }
    }
    t.draw();
    glShadeModel2(GL_FLAT);
    glEnable2(GL_ALPHA_TEST);
    glEnable2(GL_TEXTURE_2D);
    glDisable2(GL_BLEND);
}
