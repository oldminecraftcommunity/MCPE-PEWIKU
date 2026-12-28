#include "FoldingGroup.h"
#include "PlateSkin.h"
#include "../PlayerFace.h"
#include "../buttons/Button.h"
#include "../../Font.h"
#include "../../style/Frames.h"
#include "../../style/Icons.h"
#include "../../style/Colors.h"
#include "../../../Minecraft.h"

class GroupTitle : public Button
{
public:
    GroupTitle(const std::string& name, const std::string& value, bool hasFace)
        : Button(0, FoldingGroup::TitleHeight), value(value), name(name), hasFace(hasFace) {}

    std::string value;
    int nameColor = Colors::White;
    bool isOpen = false;

protected:
    void renderBackground(Minecraft* minecraft, ControlState state) override {
        if (!isOpen)
            PlateSkin::draw(minecraft, getArea(), state);
        else if (state == ControlState::Hovered)
            fill(getArea().inset(Frames::Border), Colors::RowHover);
    }

    void renderFace(Minecraft* minecraft, ControlState) override {
        constexpr int TextX = 8, FaceX = 6, TextAfterFace = 24, ValueMargin = 19, ArrowMargin = 11;
        Font* font = minecraft->font;
        const int textY = y + (height - 8) / 2;
        const int left = x + (hasFace ? TextAfterFace : TextX);
        const int right = x + width - ValueMargin - font->width(value);
        if (hasFace) PlayerFace::draw(minecraft, x + FaceX, y + (height - PlayerFace::Size) / 2);
        drawString(font, value, right, textY, isOpen ? Colors::Soft : Colors::Dim);
        drawString(font, font->cutToWidth(name, (float)(right - 6 - left)), left, textY, nameColor);

        // Both arrows have the same middle
        const Icon& arrow = isOpen ? Icons::Down : Icons::Next;
        const int arrowX = x + width - ArrowMargin - (arrow.rect.w - Icons::Next.rect.w) / 2;
        const int arrowY = y + (height - arrow.rect.h) / 2;
        Icons::drawWithShadow(minecraft, arrow, (float)arrowX, (float)arrowY, isOpen ? Colors::White : Colors::Soft);
    }

private:
    const std::string name;
    const bool hasFace;
};

FoldingGroup::FoldingGroup(const std::string& name, const std::string& value, bool hasFace)
    : title(addChild(new GroupTitle(name, value, hasFace))) {
    title.onClick = [this] {
        setOpen(!open);
        if (onToggle) onToggle();
    };
}

void FoldingGroup::setValue(const std::string& text) {
    title.value = text;
}

void FoldingGroup::setNameColor(int color) {
    title.nameColor = color;
}

void FoldingGroup::setOpen(bool isOpen) {
    open = title.isOpen = isOpen;
    for (size_t i = 1; i < children.size(); ++i)
        children[i]->visible = isOpen;
}

void FoldingGroup::setupPositions() {
    title.setArea(IntRectangle(x, y, width, TitleHeight));
    height = TitleHeight;
    for (size_t i = 1; open && i < children.size(); ++i) {
        GuiElement& child = *children[i];
        child.x = x;
        child.y = y + height;
        child.width = width;
        child.setupPositions();
        height += child.height;
    }
    height += Gap;
}

void FoldingGroup::render(Minecraft* minecraft, int xm, int ym) {
    if (open) {
        constexpr int Edge = Frames::Border;
        const int top = y + TitleHeight, bottom = y + height - Gap;
        PlateSkin::draw(minecraft, IntRectangle(x, y, width, bottom - y));
        fill(x + Edge, top - 2, x + width - Edge, top - 1, Colors::GroupDark);
        fill(x + Edge, top - 1, x + width - Edge, top, Colors::GroupLight);
        if (hasSideLine) fill(x + 9, top + 4, x + 10, bottom - 6, Colors::GroupSide);
    }
    for (auto& child : children)
        if (child->visible) child->render(minecraft, xm, ym);
}
