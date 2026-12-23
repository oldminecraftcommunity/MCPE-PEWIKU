#pragma once

// ARGB
namespace GuiColors {
constexpr int White = 0xffffffff;

// On controls
constexpr int Text = 0xffe0e0e0;
constexpr int HoveredText = 0xffffffa0;
constexpr int PressedText = 0xffcdb9a6;
constexpr int DisabledText = 0xff8c817d;
constexpr int Placeholder = 0xff8d8988; // in an empty text box

// Over the background
constexpr int Label = White;
constexpr int Hint = 0xffbbbbbb;

constexpr int Dim = 0x7f000000;     // over the panorama or the game
constexpr int Sidebar = 0xff958782; // behind the buttons of categories
constexpr int Row = 0x50000000;     // of a list over the dimmed background
constexpr int PressedRow = 0x90000000;
constexpr int ListBottom = 0xff333333; // in a frame
constexpr int Badge = 0xffb03a30;      // with a number on a button
} // namespace GuiColors
