#include "NameTag.h"
#include "../../Gui.h"
#include "../../style/Colors.h"
#include "../../style/ControlState.h"
#include "../../style/Frames.h"
#include "../../../Minecraft.h"
#include "../../../renderer/Tesselator.h"
#include "../../../../platform/input/Mouse.h"
#include "../../../../util/Mth.h"

constexpr float PlateShade = 0.7f;

// In window pixels: the plate moves with the pointer, and its text keeps whole pixels
constexpr int PointerOffset = 10;
constexpr int ScreenMargin = 4;

void NameTag::render(Minecraft* minecraft, const std::string& name) {
    const int textScale = Gui::scale.nameTextPixels();
    const int margin = Frames::Border * Gui::scale.value + 2 * textScale;
    const int width = minecraft->font->width(name) * textScale + 2 * margin;
    const int height = 8 * textScale + 2 * margin;

    const int right = minecraft->width - ScreenMargin;
    const int x = Mth::Max(ScreenMargin, Mth::Min(Mouse::getX() + PointerOffset, right - width));
    const int y = Mth::Max(ScreenMargin, Mouse::getY() - PointerOffset - height);

    const float toGui = Gui::scale.toGui(1);
    drawShaded(PlateShade, false, [&] {
        Frames::draw(minecraft, NewFrames::Button, x * toGui, y * toGui, width * toGui, height * toGui);
    });

    Tesselator& t = Tesselator::instance;
    glEnable2(GL_BLEND);
    t.scale2d(textScale * toGui, textScale * toGui);
    minecraft->font->drawShadow(
        name, (float)(x + margin) / textScale, (float)(y + margin) / textScale, Colors::ItemName
    );
    t.resetScale();
}
