#include "OptionsGroup.h"
#include "OptionsItem.h"
#include "../../style/GuiColors.h"
#include "../../../Minecraft.h"
#include "../../../../locale/I18n.h"

OptionsGroup::OptionsGroup(const std::string& titleId) : title(I18n::get(titleId)) {}

OptionsGroup& OptionsGroup::add(Minecraft* minecraft, const Options::Option* option) {
    if (!minecraft->options.hideOption(option)) addChild(new OptionsItem(minecraft, option));
    return *this;
}

void OptionsGroup::setupPositions() {
    constexpr int TitleHeight = 10, Indent = 10, RightMargin = 4, Gap = 3;
    height = TitleHeight;
    for (auto& child : children) {
        child->x = x + Indent;
        child->y = y + height;
        child->width = width - Indent - RightMargin;
        child->setupPositions();
        height += child->height + Gap;
    }
}

void OptionsGroup::render(Minecraft* minecraft, int xm, int ym) {
    drawString(minecraft->font, title, x + 2, y, GuiColors::Label);
    GuiElementContainer::render(minecraft, xm, ym);
}
