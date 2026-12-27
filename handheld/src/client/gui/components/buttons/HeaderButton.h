#pragma once

#include "TextButton.h"
#include "../../style/Icons.h"
#include <optional>

// A button in a HeaderBar: a text, a sign or both. It is as wide as they need in the current language.
class HeaderButton : public TextButton
{
public:
    static constexpr int Height = 20;
    static constexpr int TextSpace = 14, BackSpace = 10; // at both ends of a text together

    explicit HeaderButton(const std::string& textId, ButtonColor color = ButtonColor::Grey, int textSpace = TextSpace);
    /// @param iconWidth The place of the drawing before the text
    explicit HeaderButton(const Icon& icon, const std::string& textId = "", int iconWidth = 10);

    void setIcon(const Icon& newIcon) { icon = newIcon; }
    void translate(Font& font) override;

protected:
    void renderFace(Minecraft* minecraft, ControlState state) override;

private:
    const std::string textId;
    const int textSpace;
    std::optional<Icon> icon;
    int iconWidth = 0;
};
