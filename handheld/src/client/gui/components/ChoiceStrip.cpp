#include "ChoiceStrip.h"
#include "ChoiceLayout.h"
#include "buttons/Button.h"
#include "rows/PlateSkin.h"
#include "../Font.h"
#include "../style/Frames.h"
#include "../style/Icons.h"
#include "../style/Colors.h"
#include "../../Minecraft.h"
#include "../../renderer/entity/ItemRenderer.h"
#include <vector>

constexpr int ItemSpace = 21, PadlockSpace = 12;

class ChoicePart : public Button
{
public:
    explicit ChoicePart(const ChoiceStrip::Choice& choice) : choice(choice) { active = !choice.isLocked; }

    int getContentWidth(Font& font) const {
        return font.width(choice.text) + (choice.item.isNull() ? 0 : ItemSpace) + (choice.isLocked ? PadlockSpace : 0);
    }

    const ChoiceStrip::Choice choice;

protected:
    void renderBackground(Minecraft* minecraft, ControlState state) override {
        const IntRectangle inside = getArea().inset(Frames::Border);
        if (state == ControlState::Hovered) fill(inside, Colors::RowHover);
        if (!isDown(state)) return;
        glColor4f2(1, 1, 1, 1);
        Frames::draw(minecraft, NewFrames::RowChosen, inside);
    }

    void renderFace(Minecraft* minecraft, ControlState state) override {
        Font& font = *minecraft->font;
        const bool isBright = chosen || state == ControlState::Hovered;
        const int color = isBright ? Colors::White : active ? Colors::Soft : Colors::Off;
        // In a narrow window a long text loses its end
        const int spare = width - getContentWidth(font);
        const std::string text =
            spare < 0 ? font.cutToWidth(choice.text, font.width(choice.text) + (float)spare) : choice.text;
        int left = x + (spare > 0 ? spare / 2 : 0);
        const int textY = y + (height - 8) / 2;
        if (!choice.item.isNull()) {
            constexpr int Size = 16;
            ItemRenderer::renderGuiItem(
                minecraft->textures, &choice.item, (float)left, y + (height - Size) / 2.0f, Size, isBright ? 1 : 0.8f
            );
            left += ItemSpace;
        }
        drawString(&font, text, left, textY, color);
        if (choice.isLocked) {
            const int padlockX = left + font.width(text) + PadlockSpace - NewIcons::Lock.rect.w;
            Icons::drawWithShadow(minecraft, NewIcons::Lock, (float)padlockX, (float)textY, color);
        }
    }
};

ChoiceStrip::ChoiceStrip(Font& font, int columns) : font(font), columns(columns) {}

ChoicePart& ChoiceStrip::at(int index) const {
    return static_cast<ChoicePart&>(*children[index]);
}

void ChoiceStrip::add(const Choice& choice) {
    const int index = (int)children.size();
    addChild(new ChoicePart(choice)).onClick = [this, index] {
        if (index == chosen) return;
        choose(index);
        if (onChoose) onChoose(index);
    };
}

void ChoiceStrip::choose(int index) {
    chosen = index;
    for (int i = 0; i < (int)children.size(); ++i)
        at(i).chosen = i == index;
}

void ChoiceStrip::setActive(bool isActive) {
    for (int i = 0; i < (int)children.size(); ++i)
        at(i).active = isActive && !at(i).choice.isLocked;
}

void ChoiceStrip::setupPositions() {
    const int count = (int)children.size();
    std::vector<int> widths, spans;
    int lineHeight = ChoiceLayout::LineHeight;
    for (int i = 0; i < count; ++i) {
        widths.push_back(at(i).getContentWidth(font));
        spans.push_back(at(i).choice.places);
        if (!at(i).choice.item.isNull()) lineHeight = ChoiceLayout::LineWithItems;
    }
    if (columns > 0) {
        const auto places = ChoiceLayout::place(x, y, width, lineHeight, columns, spans);
        for (int i = 0; i < count; ++i)
            at(i).setArea(places.parts[i]);
        plate = places.whole;
    } else {
        const auto parts = ChoiceLayout::split(x, width, widths);
        for (int i = 0; i < count; ++i)
            at(i).setArea(IntRectangle(parts[i].x, y, parts[i].width, lineHeight));
        plate = IntRectangle(x, y, width, lineHeight);
    }
    height = plate.h;
}

void ChoiceStrip::render(Minecraft* minecraft, int xm, int ym) {
    PlateSkin::draw(minecraft, plate);
    GuiElementContainer::render(minecraft, xm, ym);
}
