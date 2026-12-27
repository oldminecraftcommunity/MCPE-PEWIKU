#pragma once

// Pictures with the parts of the interface
struct Sheet {
    const char* name;
    int width, height;

    constexpr Sheet(const char* name, int width, int height) : name(name), width(width), height(height) {}
    constexpr Sheet(const char* name, int size) : Sheet(name, size, size) {}
};

namespace Sheets {
constexpr Sheet Controls = {"pewiku/controls.png", 128};
constexpr Sheet Sprites = {"gui/spritesheet.png", 128};
constexpr Sheet Status = {"gui/icons.png", 256};
constexpr Sheet Gui = {"gui/gui.png", 256};
constexpr Sheet Touch = {"gui/touchgui.png", 256};
constexpr Sheet Options = {"gui/touchgui2.png", 256};
} // namespace Sheets

// Of the new interface, a file for each purpose. README.md next to them says what is where.
namespace NewSheets {
constexpr Sheet Controls = {"pewiku/gui/controls.png", 128, 64};
constexpr Sheet WhiteIcons = {"pewiku/gui/icons/white.png", 128, 64};
constexpr Sheet ColorIcons = {"pewiku/gui/icons/color.png", 64};
constexpr Sheet Containers = {"pewiku/gui/containers.png", 128};
constexpr Sheet Status = {"pewiku/gui/status.png", 64};
constexpr Sheet Hotbar = {"pewiku/gui/hotbar.png", 32};
constexpr Sheet Touch = {"pewiku/gui/touch.png", 256, 128};
constexpr Sheet Logo = {"pewiku/gui/logo.png", 256, 64};
} // namespace NewSheets
