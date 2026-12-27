#include "CategoryColumn.h"
#include "CategoryColumnLayout.h"
#include "buttons/Button.h"
#include "../Font.h"
#include "../style/Colors.h"
#include "../../Minecraft.h"
#include <string>
#include <utility>

class CategoryButton : public Button
{
public:
    explicit CategoryButton(const Icon& icon) : icon(icon) {}

    int badge = 0;
    IntRectangle cell;

protected:
    void renderFace(Minecraft* minecraft, ControlState state) override {
        const bool isHovered = state == ControlState::Hovered;
        if (isHovered) fill(cell, Colors::RowHover);
        const float x = cell.x + (cell.w - icon.rect.w) / 2.0f, y = cell.y + (cell.h - icon.rect.h) / 2.0f;
        const int color = chosen || isHovered ? Colors::White : Colors::Count;
        if (icon.kind == Icon::White)
            Icons::drawWithShadow(minecraft, icon, x, y, color);
        else
            Icons::draw(minecraft, icon, x, y, color);
        if (badge > 0) renderBadge(*minecraft->font);
    }

private:
    void renderBadge(Font& font) {
        const std::string text = std::to_string(badge);
        const int left = cell.x + 15;
        fill(left, cell.y, left + font.width(text) + 3, cell.y + 10, ControlColors::Badge);
        font.draw(text, left + 2.0f, cell.y + 1.0f, Colors::White);
    }

    const Icon icon;
};

CategoryButton& CategoryColumn::at(int index) const {
    return static_cast<CategoryButton&>(*children[index]);
}

void CategoryColumn::add(const Icon& icon, const std::function<void()>& onClick) {
    CategoryButton& button = addChild(new CategoryButton(icon));
    button.onClick = onClick;
    button.chosen = (int)children.size() - 1 == chosen;
}

void CategoryColumn::choose(int index) {
    chosen = index;
    for (int i = 0; i < (int)children.size(); ++i)
        at(i).chosen = i == index;
}

void CategoryColumn::setBadge(int index, int number) {
    at(index).badge = number;
}

void CategoryColumn::setupPositions() {
    const auto layout = CategoryColumnLayout::calculate(getArea(), (int)children.size());
    for (int i = 0; i < (int)children.size(); ++i) {
        at(i).setArea(layout.button(i));
        at(i).cell = layout.cell(i);
    }
}

void CategoryColumn::render(Minecraft* minecraft, int xm, int ym) {
    const IntRectangle area = getArea();
    const int lineX = area.right();
    const IntRectangle tab = CategoryColumnLayout::calculate(area, (int)children.size()).tab(chosen);

    fill(area.x, area.y, tab.x, area.bottom(), Colors::Ground);
    for (const auto& [top, bottom] : {std::pair(area.y, tab.y), std::pair(tab.bottom(), area.bottom())}) {
        if (top >= bottom) continue;
        fill(tab.x, top, lineX, bottom, Colors::Ground);
        fill(lineX, top, lineX + 1, bottom, Colors::Line);
    }
    // The light comes from above, so the hollow has a shadow there and a light edge below
    fill(tab, Colors::ListShade);
    fill(tab.x, tab.y, tab.right(), tab.y + 2, Colors::TabTop);
    fill(tab.x, tab.y, tab.x + 2, tab.bottom(), Colors::TabLeft);
    fill(tab.x, tab.bottom() - 2, tab.right(), tab.bottom(), Colors::TabBottom);
    fill(tab.x, tab.bottom() - 2, tab.x + 1, tab.bottom() - 1, Colors::TabLeft);

    GuiElementContainer::render(minecraft, xm, ym);
}
