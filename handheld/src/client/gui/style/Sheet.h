#pragma once

// Pictures with the parts of the interface
struct Sheet {
    const char* name;
    int size;
};

namespace Sheets {
constexpr Sheet Controls = {"pewiku/controls.png", 128};
constexpr Sheet Sprites = {"gui/spritesheet.png", 128};
constexpr Sheet Status = {"gui/icons.png", 256};
constexpr Sheet Gui = {"gui/gui.png", 256};
constexpr Sheet Touch = {"gui/touchgui.png", 256};
constexpr Sheet Options = {"gui/touchgui2.png", 256};
} // namespace Sheets
