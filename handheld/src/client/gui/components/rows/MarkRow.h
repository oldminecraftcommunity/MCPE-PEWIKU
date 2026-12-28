#pragma once

#include "../buttons/Button.h"
#include <string>

// One of several under each other, with a mark in the chosen one
class MarkRow : public Button
{
public:
    static constexpr int Height = 16, Inset = 3; // of the mark

    explicit MarkRow(const std::string& text);

    const std::string text;

protected:
    void renderBackground(Minecraft* minecraft, ControlState state) override;
    void renderFace(Minecraft* minecraft, ControlState state) override;
};
