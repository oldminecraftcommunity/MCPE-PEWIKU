#pragma once

#include "OptionsPage.h"

// Without a touchscreen only what the mouse needs
class ControlsPage : public OptionsPage
{
public:
    explicit ControlsPage(PageScreen& screen);
    void tick() override;

private:
    void build();

    bool hasTouchscreen = false;
};
